#!/usr/bin/env python
"""Did the original's linker fold identical functions (/OPT:ICF)? Read the answer off the image.

    python tools/compiler-internals/icf_probe.py [--min N] [-v]
    python tools/compiler-internals/icf_probe.py --dll PATH.dll PATH.map     identical bodies in one of our links

Three measurements:

 1. Identical bodies. Two functions that compiled to the same code survive a link without folding as two
    copies. Bodies are compared position-independently: the rel32 of every direct call/jump is replaced by
    its absolute target and a jump table by its targets relative to the function, so two copies of the same
    code at different addresses compare equal. With ICF there must be none (apart from functions that are
    not COMDATs, i.e. the hand-written assembly of the CRT).

 2. Folded addresses. A folded function is one address with the callers of several source functions. The
    visible trace is a tiny function used in roles that cannot belong to one source function:
      - called with `ecx` loaded with different global objects (a method of several classes), or both as a
        method (ecx set right before the call) and as a plain function;
      - called with a different number of pushed arguments cleaned by the caller;
      - stored in unrelated callback tables.

 3. The census of trivial bodies (`ret`, `xor eax, eax; ret`, `mov eax, 1; ret`, `ret N`, ...). A C++ program
    of this size has dozens of source functions with such bodies; without folding each would be its own copy.
"""
import collections
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unit_evidence as ue                                                                     # noqa: E402
import unit_image as ui                                                                        # noqa: E402

GAME_END = ue.GAME_END


def canon(f, img):
    """Position-independent bytes of a function (None when it has holes we cannot canonicalise)."""
    out = []
    for i in f.insns:
        b = img.bytes(i.a, i.n)
        if i.kind in ('call', 'jmp', 'jcc') and i.tgt is not None and i.n >= 5:
            tgt = i.tgt
            if f.a <= tgt < f.end:
                tgt = ('in', tgt - f.a)
            out.append((b[:i.n - 4], tgt))
        elif i.kind == 'switch':
            out.append((b[:i.n - 4], ('in', i.tgt - f.a)))
        else:
            # an absolute address inside the function (jump table base, byte table) is made relative
            fixed = b
            for v, how in i.refs:
                if f.a <= v < f.end:
                    k = b.find(struct.pack('<I', v))
                    if k >= 0:
                        fixed = b[:k] + b'\0\0\0\0' + b[k + 4:]
                        out.append(('rel', v - f.a))
            out.append(fixed)
    for t, n in f.tables:
        out.append(tuple(img.u32(t + k) - f.a for k in range(0, n, 4)))
    return tuple(out)


def text(f):
    return '; '.join(('%s %s' % (i.m, i.o)).strip() for i in f.insns)


def main(argv):
    an = ue.Analysis()
    funcs, img = an.funcs, an.img
    verbose = '-v' in argv
    game = [a for a in an.order if a < GAME_END]
    lib = [a for a in an.order if a >= GAME_END]

    # 1. identical bodies
    for label, sel in (('game code', game), ('library and CRT code', lib), ('whole image', an.order)):
        groups = collections.defaultdict(list)
        for a in sel:
            f = funcs[a]
            if len(f.insns) == 1 and f.insns[0].kind == 'ijmp':
                continue                         # import thunks: one per import, never identical
            groups[canon(f, img)].append(a)
        dup = [g for g in groups.values() if len(g) > 1]
        print('%-22s %4d functions, %4d distinct bodies, %d bodies occurring more than once (%d functions)' % (
            label, len(sel), len(groups), len(dup), sum(len(g) for g in dup)))
        if label != 'whole image':
            for g in sorted(dup, key=lambda g: g[0])[:12 if not verbose else 999]:
                f = funcs[g[0]]
                print('     %d x  %s   %s' % (len(g), ' '.join('%08x' % a for a in g[:6]), text(f)[:70]))

    # 3. census of trivial bodies in game code
    print()
    print('trivial bodies in game code (at most 3 instructions), how many addresses carry each:')
    triv = collections.defaultdict(list)
    for a in game:
        f = funcs[a]
        if len(f.insns) <= 3 and f.insns[-1].kind == 'ret':
            triv[text(f)].append(a)
    for t, addrs in sorted(triv.items(), key=lambda kv: (len(kv[1]), kv[0])):
        print('     %d x  %-44s %s' % (len(addrs), t, ' '.join('%08x %s' % (a, funcs[a].name) for a in addrs[:2])))
    print('  -> %d trivial bodies, %d of them at exactly one address' % (
        len(triv), sum(1 for v in triv.values() if len(v) == 1)))

    # 2. one address in several roles
    print()
    print('addresses used in roles that one source function cannot have (callee of at most %d instructions):' % 6)
    callers = collections.defaultdict(list)
    for a in game:
        f = funcs[a]
        for k, i in enumerate(f.insns):
            if i.kind == 'call' and i.tgt in funcs and i.tgt < GAME_END:
                # the value of ecx at the call, when it was loaded with a constant in the same block
                this = None
                j = k - 1
                while j >= 0 and k - j < 10:
                    p = f.insns[j]
                    if p.kind in ('call', 'icall', 'xcall', 'jmp', 'jcc', 'ret', 'switch'):
                        break
                    if p.wr & 2:
                        if p.m == 'mov' and p.o.startswith('ecx, 0x'):
                            this = int(p.o[5:], 16)
                        elif p.m in ('mov', 'lea'):
                            this = 'var'
                        break
                    j -= 1
                # caller cleanup right after the call
                nx = f.insns[k + 1] if k + 1 < len(f.insns) else None
                clean = int(nx.o[5:], 0) if nx is not None and nx.m == 'add' and nx.o.startswith('esp, ') else 0
                callers[i.tgt].append((a, i.a, this, clean))
    dataref = collections.Counter()
    for name in ('.rdata', '.data'):
        s, vs, rs, ro = img.sections[name]
        blob = img.d[ro:ro + rs]
        for k in range(0, len(blob) - 3, 4):
            v = struct.unpack_from('<I', blob, k)[0]
            if v in funcs:
                dataref[v] += 1
    coderef = collections.defaultdict(set)
    for a in an.order:
        for i in funcs[a].insns:
            for v, how in i.refs:
                if how in ('f', 'i') and v in funcs:
                    coderef[v].add(a)
    shown = 0
    for a in game:
        f = funcs[a]
        if len(f.insns) > 6 or f.insns[-1].kind != 'ret':
            continue
        cs = callers.get(a, [])
        objs = set(t for _, _, t, _ in cs if isinstance(t, int))
        plain = sum(1 for _, _, t, _ in cs if t is None)
        cleans = set(c for _, _, _, c in cs)
        reads_ecx = bool(an.uses[a] & 2)
        roles = []
        if len(objs) > 1 and not reads_ecx:
            roles.append('called as a method of %d different global objects although it never reads ecx' % len(objs))
        if objs and plain and not reads_ecx:
            roles.append('called %d x with ecx loaded and %d x without' % (len(cs) - plain, plain))
        if len(cleans) > 1:
            roles.append('callers clean up %s bytes of arguments' % '/'.join(str(c) for c in sorted(cleans)))
        if dataref[a] + len(coderef[a]) > 1 and len(f.insns) <= 2:
            roles.append('address taken at %d places (%d in data tables, %d functions)' % (
                dataref[a] + len(coderef[a]), dataref[a], len(coderef[a])))
        if roles:
            shown += 1
            print('  %08x %-40s  %s' % (a, f.name[:40], text(f)[:50]))
            for r in roles:
                print('        %s' % r)
            if verbose:
                for c, at, t, cl in cs[:12]:
                    print('           %08x in %-40s ecx=%s cleanup=%d' % (
                        at, funcs[c].name[:40], hex(t) if isinstance(t, int) else t, cl))
    print('  -> %d such addresses' % shown)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
