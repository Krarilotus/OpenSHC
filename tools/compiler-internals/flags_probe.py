#!/usr/bin/env python
"""Which compiler settings of the original can be read off the image, and what does each read?

    python tools/compiler-internals/flags_probe.py [-v]

Prints one block per setting. Every number is a census over the game's own functions (below the import thunks
at unit_evidence.GAME_END) with the library/CRT part of the image as the contrast where that helps.

  frame pointers   which functions have `push ebp; mov ebp, esp` and why (aligned locals, C++ EH, __asm);
                   a function left over would be a /Oy- or /Od function
  ebp as a GPR     /Oy- is invisible in a function that never addresses its frame; such a function only
                   never uses ebp. How many do that anyway (the allocator takes ebp last)?
  /O2 vs /O1       function alignment and the size idioms (`xor r, r; inc r`, `push imm8; pop r`)
  /Ob              same-unit callees small enough for /Ob2 to inline that are nevertheless called
  /GS, /arch, intrinsics, /GF   presence counts
"""
import collections
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unit_evidence as ue                                                                     # noqa: E402
import unit_image as ui                                                                        # noqa: E402

GAME_END = ue.GAME_END
ASM_ONLY = set(('lodsb', 'lodsw', 'lodsd', 'stosb', 'stosw', 'loop', 'jecxz', 'xchg', 'cld', 'std', 'bswap',
                'rol', 'ror', 'rcl', 'rcr', 'shld', 'shrd', 'movsb', 'movsw', 'scasb', 'cmpsb', 'pushal', 'popal',
                'pushfd', 'popfd', 'lahf', 'sahf', 'xlatb', 'repne scasb', 'rep stosb', 'rep stosw', 'rep movsw'))


def has_frame(f):
    i = f.insns
    return len(i) > 2 and i[0].m == 'push' and i[0].o == 'ebp' and i[1].m == 'mov' and i[1].o == 'ebp, esp'


def main(argv):
    verbose = '-v' in argv
    an = ue.Analysis()
    funcs, img = an.funcs, an.img
    game = [funcs[a] for a in an.order if a < GAME_END]
    lib = [funcs[a] for a in an.order if a >= GAME_END and not (len(funcs[a].insns) == 1 and funcs[a].insns[0].kind == 'ijmp')]

    # ---- frame pointers
    print('== frame pointers (/Oy-, /Od, #pragma optimize) ==')
    cause = collections.defaultdict(list)
    # functions whose reimplementation in this tree is (partly) an __asm block
    import unit_build
    asm_src = set()
    for path, addrs in unit_build.sources().items():
        text = unit_build.read(os.path.join(ui.ROOT, path))
        if '__asm' in text or 'Asm.hpp' in text or '.asm.hpp' in text:      # asm macros live in *Asm.hpp
            asm_src.update(addrs)
    for f in game:
        if not has_frame(f):
            continue
        ins = f.insns
        if any(i.m == 'and' and i.o.startswith('esp, 0xffffff') for i in ins[:6]):
            cause['locals aligned to 8 or more (and esp, -N)'].append(f)
        elif any('fs:' in i.o for i in ins[:10]):
            cause['C++ exception / SEH frame (fs:[0])'].append(f)
        elif any(i.m in ('mov', 'cmp') and i.o.endswith(', 0') and i.o.split(',')[0] in ui.REGNAMES for i in ins) or \
                any(i.m in ASM_ONLY for i in ins):
            cause['handwritten __asm block (mov or cmp reg, 0, string or rotate instructions)'].append(f)
        elif f.a in asm_src:
            cause['handwritten __asm block (our matching reimplementation is an __asm block)'].append(f)
        elif any(i.m == 'mov' and i.o.startswith('dword ptr [ebp -') and i.o.endswith(', ecx') for i in ins[2:7]):
            cause['`this` stored to the frame at entry (unoptimised)'].append(f)
        else:
            cause['unexplained'].append(f)
    total = sum(len(v) for v in cause.values())
    print('game functions with an ebp frame: %d of %d' % (total, len(game)))
    for k, v in sorted(cause.items(), key=lambda kv: -len(kv[1])):
        print('  %3d  %s' % (len(v), k))
        if verbose or k == 'unexplained' or k.startswith('`this`'):
            for f in v:
                print('         %08x %-44s %s' % (f.a, f.name[:44], '; '.join('%s %s' % (i.m, i.o) for i in f.insns[2:6])))

    # ---- ebp as a general register
    print()
    print('== ebp as a general register ==')
    tab = collections.Counter()
    for f in game:
        if has_frame(f):
            continue
        saved = set(i.o for i in f.insns if i.m == 'push' and i.o in ('ebx', 'esi', 'edi', 'ebp'))
        uses_ebp = any('ebp' in i.o for i in f.insns)
        stack = any(i.o.startswith('dword ptr [esp') and i.m == 'mov' for i in f.insns)
        tab[(len(saved & set(('ebx', 'esi', 'edi'))), uses_ebp, stack)] += 1
    full = sum(v for (n, e, s), v in tab.items() if n == 3)
    print('frameless functions that save ebx, esi and edi: %d; of those using ebp too: %d, not using it: %d' % (
        full, sum(v for (n, e, s), v in tab.items() if n == 3 and e), sum(v for (n, e, s), v in tab.items() if n == 3 and not e)))
    print('   ... not using ebp although they store a value to a stack slot: %d' % tab[(3, False, True)])
    print('   (a function that never addresses its frame looks the same with and without /Oy-, apart from this)')

    # ---- /O2 vs /O1
    print()
    print('== /O2 against /O1 (speed against size) ==')
    for label, sel in (('game', game), ('library/CRT', lib)):
        al = sum(1 for f in sel if f.a % 16 == 0)
        incs = pp = 0
        for f in sel:
            for a, b in zip(f.insns, f.insns[1:]):
                if a.m == 'xor' and b.m == 'inc' and a.o.split(',')[0] == b.o:
                    incs += 1
                if a.m == 'push' and b.m == 'pop' and a.o.startswith('0x') or (a.m == 'push' and a.o.isdigit() and b.m == 'pop'):
                    pp += 1
        loops = sum(1 for f in sel for i in f.insns if (i.m == 'lea' and i.o in ('esp, [esp]', 'ecx, [ecx]', 'ebx, [ebx]'))
                    or (i.m == 'mov' and i.o in ('edi, edi',)) or i.m == 'nop')
        print('%-12s %4d functions, %4d start on a 16-byte boundary (%.0f%%); `xor r,r; inc r`: %d; '
              '`push imm; pop r`: %d; loop-alignment fillers: %d' % (label, len(sel), al, 100.0 * al / len(sel), incs, pp, loops))

    # ---- /Ob
    print()
    print('== /Ob: small callees in the caller\'s own unit that are called, not inlined ==')
    small = collections.Counter()
    sites = 0
    for s in an.sites():
        if s['kept'] and s['callee'] < GAME_END:
            n = len(funcs[s['callee']].insns)
            sites += 1
            small[min(n, 40) // 5 * 5] += 1
    print('KEPT call sites (callee proven to be in the caller\'s unit) by callee length in instructions:')
    for k in sorted(small):
        print('   %2d-%-3s %4d' % (k, '%d' % (k + 4) if k < 40 else '', small[k]))
    tiny = [(len(funcs[s['callee']].insns), s) for s in an.sites() if s['kept'] and s['callee'] < GAME_END]
    tiny.sort(key=lambda x: (x[0], x[1]['site']))
    seen = set()
    for n, s in tiny:
        if s['callee'] in seen or n > 6:
            continue
        seen.add(s['callee'])
        c = funcs[s['callee']]
        print('   %08x %-40s %2d insns, called from %s' % (c.a, c.name[:40], n, funcs[s['caller']].name[:34]))
        if len(seen) >= (40 if verbose else 8):
            break

    # ---- presence counts
    print()
    print('== presence counts in game code ==')
    cookie = sum(1 for f in game if any(i.kind == 'call' and i.tgt == 0x57f755 for i in f.insns))
    sse = sum(1 for f in game if any('xmm' in i.o for i in f.insns))
    x87 = sum(1 for f in game if any(i.m.startswith('f') and i.m != 'fs' for i in f.insns))
    ftol = sum(1 for f in game for i in f.insns if i.kind == 'call' and i.tgt is not None and i.tgt >= GAME_END
               and funcs.get(i.tgt) is not None and funcs[i.tgt].insns and funcs[i.tgt].insns[0].m in ('fnstcw', 'cmp')
               and any(x.m == 'fistp' for x in funcs[i.tgt].insns))
    fist = sum(1 for f in game for i in f.insns if i.m == 'fistp')
    repm = sum(1 for f in game for i in f.insns if i.m.startswith('rep movs'))
    reps = sum(1 for f in game for i in f.insns if i.m.startswith('rep stos'))
    chk = sum(1 for f in game if any(i.kind == 'call' and i.tgt == 0x5834a0 for i in f.insns))
    print('/GS      functions ending in __security_check_cookie: %d' % cookie)
    print('/arch    functions with SSE registers: %d; with x87: %d' % (sse, x87))
    print('float->int  calls to the CRT helper (_ftol2): %d; inline fistp: %d  (inline only = /QIfist or handwritten)' % (ftol, fist))
    print('intrinsics  inline `rep movs`: %d, `rep stos`: %d (memcpy/memset expanded inline: /Oi, part of /O2)' % (repm, reps))
    print('stack probes  functions calling _chkstk (frame of a page or more): %d' % chk)
    # string pooling
    users = collections.defaultdict(set)
    for f in game:
        for i in f.insns:
            for v, how in i.refs:
                if how == 'i' and img.rdata_lo <= v < img.rdata_hi:
                    users[v].add(f.a)
    shared = sum(1 for v, u in users.items() if len(u) > 1)
    print('/GF      .rdata constants pushed by more than one function: %d of %d (pooled literals)' % (shared, len(users)))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
