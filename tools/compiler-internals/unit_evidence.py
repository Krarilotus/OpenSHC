#!/usr/bin/env python
"""Per call site of the original image: did the caller know which registers the callee writes?

    python tools/compiler-internals/unit_evidence.py [--out DIR] [--site ADDR] [--func NAME]

c2.dll kills only the volatile registers a callee writes when the callee was compiled earlier in the same
translation unit (`LoAddCallScratchRegs` 0x10c3f5f0 reading the set `MscCollectUsedRegs` 0x10ba2030 stored), and
all of eax/ecx/edx otherwise. `MscCollectUsedRegs` ORs in the kill set of every call inside the callee, so a call
the callee makes to a function outside its unit (or an import, or through a pointer) makes it write all three.
A member of a call cycle is compiled before one of its callees, so it writes all three as well.

So, from the image alone:

  KEPT    the caller reads eax/ecx/edx after a call although nothing wrote it since before the call, and the
          callee (with everything it calls, transitively) does not write that register. Proof that caller,
          callee and the callee's whole call tree were one translation unit, callee compiled first.
  RELOAD  the caller loads a register with the same register/constant right before and right after a call
          whose callee (optimistically) leaves that register alone. Evidence that the caller did NOT know the
          callee: another unit, or the callee's tree leaves its unit. `leaf` marks callees that call nothing,
          where the callee's write set is exact.
  ANOMALY the caller reads ecx after a call whose callee writes ecx (a contradiction of the model unless the
          callee returns a value in ecx, i.e. is hand-written assembly).

Writes `call_sites.tsv` (one row per direct call site with evidence), `pairs.tsv` (caller/callee pairs with the
evidence counts) and prints the totals. `--site`/`--func` print the analysis of one site or one caller.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unit_image as ui                                                                        # noqa: E402

VOL = ui.VOL
# End of the game's own objects: the import thunks (`jmp [IAT]`) that follow WinMain. Above it are a VS2003-built
# library and the static CRT, whose hand-written assembly does not follow the compiler's register contract
# (`_chkstk`, `__SEH_prolog`, `__security_check_cookie` -> `__report_gsfailure` reads every register).
GAME_END = 0x57cf90


class Analysis(object):
    def __init__(self):
        self.funcs = ui.load()
        self.img = ui.Image()
        self.order = sorted(self.funcs)
        self.callees = {}
        for a, f in self.funcs.items():
            cs = set(t for _, t in f.calls) | set(t for _, t in f.tails)
            cs.discard(a)
            self.callees[a] = cs
        self.scc_of = {}
        self.sccs = []
        self._tarjan()
        self.wopt = {}
        self.closed = {}        # callee tree makes no call that leaves the known direct-call graph
        self._wopt()
        self.succ = {}
        self.uses = {}
        self._uses()

    # ------------------------------------------------------------------ call graph
    def _tarjan(self):
        index = {}
        low = {}
        on = set()
        stack = []
        counter = [0]
        for root in self.order:
            if root in index:
                continue
            work = [(root, iter(sorted(c for c in self.callees[root] if c in self.funcs)))]
            index[root] = low[root] = counter[0]
            counter[0] += 1
            stack.append(root)
            on.add(root)
            while work:
                v, it = work[-1]
                advanced = False
                for w in it:
                    if w not in index:
                        index[w] = low[w] = counter[0]
                        counter[0] += 1
                        stack.append(w)
                        on.add(w)
                        work.append((w, iter(sorted(c for c in self.callees[w] if c in self.funcs))))
                        advanced = True
                        break
                    elif w in on:
                        low[v] = min(low[v], index[w])
                if advanced:
                    continue
                work.pop()
                if work:
                    low[work[-1][0]] = min(low[work[-1][0]], low[v])
                if low[v] == index[v]:
                    comp = []
                    while True:
                        w = stack.pop()
                        on.discard(w)
                        comp.append(w)
                        if w == v:
                            break
                    k = len(self.sccs)
                    self.sccs.append(comp)
                    for w in comp:
                        self.scc_of[w] = k

    def _wopt(self):
        """Optimistic write set: assume every direct callee is a unit-mate compiled earlier."""
        for comp in self.sccs:                      # Tarjan emits callees before callers
            cyc = len(comp) > 1
            for a in comp:
                f = self.funcs[a]
                w = f.wdirect & VOL
                closed = True
                if f.indirect or f.imports or cyc:
                    w, closed = VOL, False
                for c in self.callees[a]:
                    if c not in self.funcs:
                        w, closed = VOL, False
                    elif self.scc_of[c] == self.scc_of[a]:
                        w, closed = VOL, False
                    else:
                        w |= self.wopt[c]
                        closed = closed and self.closed[c]
                self.wopt[a], self.closed[a] = w, closed

    def tree(self, a, memo={}):
        """Transitive direct callees of a (a included)."""
        if a in memo:
            return memo[a]
        out = set([a])
        work = [a]
        while work:
            v = work.pop()
            for c in self.callees.get(v, ()):
                if c in self.funcs and c not in out:
                    out.add(c)
                    work.append(c)
        memo[a] = out
        return out

    # ------------------------------------------------------------------ per-function flow
    def successors(self, f):
        if f.a in self.succ:
            return self.succ[f.a]
        idx = dict((i.a, k) for k, i in enumerate(f.insns))
        tables = dict(f.tables)
        succ = []
        for k, i in enumerate(f.insns):
            s = []
            kd = i.kind
            if kd in ('', 'call', 'icall', 'xcall', 'jcc'):
                nx = i.a + i.n
                if nx in idx:
                    s.append(idx[nx])
            if kd in ('jcc', 'jmp') and i.tgt in idx and (i.a, i.tgt) not in f.tails:
                s.append(idx[i.tgt])
            if kd == 'switch':
                n = tables.get(i.tgt, 0)
                for e in range(0, n, 4):
                    t = self.img.u32(i.tgt + e)
                    if t in idx:
                        s.append(idx[t])
            succ.append(s)
        self.succ[f.a] = (succ, idx)
        return self.succ[f.a]

    def _uses(self):
        """Volatile registers a function reads before writing them (its register arguments)."""
        for comp in self.sccs:
            for a in comp:
                self.uses[a] = self._entry_uses(self.funcs[a])

    def _entry_uses(self, f):
        succ, idx = self.successors(f)
        if not f.insns or f.insns[0].a != f.a:
            return 0
        local = f.a >= GAME_END          # a library function: only what its own body reads, calls not followed
        tails = dict(f.tails)
        used = 0
        seen = {}
        work = [(0, VOL)]
        while work:
            k, m = work.pop()
            while m:
                old = seen.get(k, 0)
                if m | old == old:
                    break
                seen[k] = old | m
                i = f.insns[k]
                used |= i.rd & m
                if i.kind == 'call':
                    c = i.tgt
                    if local:
                        break
                    if c in self.uses:
                        used |= self.uses[c] & m
                    m &= ~self.wopt.get(c, VOL)
                elif i.kind in ('icall', 'xcall'):
                    m = 0
                elif i.a in tails:
                    c = tails[i.a]
                    if c in self.uses and not local:
                        used |= self.uses[c] & m
                m &= ~i.wr
                s = succ[k]
                if not s:
                    break
                for x in s[1:]:
                    work.append((x, m))
                k = s[0]
        return used & VOL

    # ------------------------------------------------------------------ call sites
    def live_after(self, f, k):
        """{reg bit: witness} for eax/ecx/edx read after the call at instruction k before anything wrote them."""
        succ, idx = self.successors(f)
        tails = dict(f.tails)
        found = {}
        seen = {}
        work = [(x, VOL, ()) for x in succ[k]]
        while work:
            k2, m, through = work.pop()
            while m:
                old = seen.get(k2, 0)
                if m | old == old:
                    break
                seen[k2] = old | m
                i = f.insns[k2]
                r = i.rd & m
                if r:
                    for b in (1, 2, 4):
                        if r & b and b not in found:
                            found[b] = ('read', i.a, through)
                    m &= ~r
                p = i.push & m
                if p and i.dummy is False:
                    for b in (1, 2, 4):
                        if p & b and b not in found:
                            found[b] = ('push', i.a, through)
                    m &= ~p
                if i.kind == 'call':
                    c = i.tgt
                    u = self.uses.get(c, 0) & m
                    for b in (1, 2, 4):
                        if u & b and b not in found:
                            found[b] = ('arg', i.a, through)
                    m &= ~u
                    m &= ~self.wopt.get(c, VOL)
                    if m:
                        through = through + (c,)
                elif i.kind in ('icall', 'xcall'):
                    m = 0
                elif i.a in tails:
                    c = tails[i.a]
                    u = self.uses.get(c, 0) & m
                    for b in (1, 2, 4):
                        if u & b and b not in found:
                            found[b] = ('tailarg', i.a, through)
                    m &= ~u
                m &= ~i.wr
                s = succ[k2]
                if not s:
                    break
                for x in s[1:]:
                    work.append((x, m, through))
                k2 = s[0]
        return found

    def reload(self, f, k, callee):
        """Registers loaded with the same register/constant right before and right after the call at k."""
        out = []
        targets = set(i.tgt for i in f.insns if i.kind in ('jcc', 'jmp'))
        for bit, name in ((2, 'ecx'), (4, 'edx')):
            if self.wopt.get(callee, VOL) & bit:
                continue
            # last definition before the call, inside the block
            src = None
            j = k - 1
            steps = 0
            while j >= 0 and steps < 12:
                i = f.insns[j]
                if i.kind in ('call', 'icall', 'xcall', 'jmp', 'jcc', 'ret', 'switch'):
                    break
                if i.wr & bit:
                    if i.m in ('mov', 'lea') and i.o.startswith(name + ','):
                        src = (i.m, i.o.split(',', 1)[1].strip())
                    break
                if i.a in targets:
                    break
                j -= 1
                steps += 1
            if src is None:
                # `this` arrives in ecx and was copied to a callee-saved register (`mov esi, ecx`) with ecx left
                # alone up to the call: the copy is the value ecx still holds
                src = self.alias(f, k, bit, name, targets)
            if src is None:
                continue
            m, s = src
            if '[' in s and m == 'mov':
                continue                    # a memory reload proves nothing: the callee may have written it
            srcregs = [r for r in ui.REGNAMES if r in s]
            if any(r in ('eax', 'ecx', 'edx') for r in srcregs):
                continue
            # first touch after the call
            j = k + 1
            steps = 0
            while j < len(f.insns) and steps < 8:
                i = f.insns[j]
                if i.a in targets:
                    break
                if (i.rd | i.push) & bit:
                    break
                if i.wr & bit:
                    if i.m == m and i.o.startswith(name + ',') and i.o.split(',', 1)[1].strip() == s:
                        out.append((name, '%s %s' % (m, i.o)))
                    break
                if i.kind != '':
                    break
                if any(i.wr >> ui.FAMILY[r] & 1 for r in srcregs):
                    break
                j += 1
                steps += 1
        return out

    def alias(self, f, k, bit, name, targets):
        """('mov', R) when a straight-line run before the call at k holds `mov R, <name>` or `mov <name>, R` (R
        callee-saved) and neither register is written between that copy and the call."""
        j = k - 1
        steps = 0
        while j >= 0 and steps < 40:
            i = f.insns[j]
            if i.kind in ('call', 'icall', 'xcall', 'jmp', 'jcc', 'ret', 'switch'):
                return None
            if i.m == 'mov':
                a, _, b = i.o.partition(', ')
                r = b if a == name else a if b == name else None
                if r in ('esi', 'edi', 'ebx', 'ebp'):
                    rb = 1 << ui.FAMILY[r]
                    if all(not (x.wr & (bit | rb)) for x in f.insns[j + 1:k]):
                        return ('mov', r)
                    return None
            if i.wr & bit:
                return None
            if i.a in targets:
                return None
            j -= 1
            steps += 1
        return None

    def sites(self):
        """Yield one dict per direct call site (calls only; tail jumps have no 'after')."""
        for a in self.order:
            if a >= GAME_END:
                continue
            f = self.funcs[a]
            frame = len(f.insns) > 1 and f.insns[0].m == 'push' and f.insns[0].o == 'ebp' and \
                f.insns[1].m == 'mov' and f.insns[1].o == 'ebp, esp'
            for k, i in enumerate(f.insns):
                if i.kind != 'call' or i.tgt not in self.funcs or i.tgt == a:
                    continue
                c = i.tgt
                live = self.live_after(f, k)
                w = self.wopt[c]
                kept = dict((b, v) for b, v in live.items() if not w & b)
                anomaly = dict((b, v) for b, v in live.items() if w & b and b == 2 and self.funcs[c].wdirect & 2)
                rel = self.reload(f, k, c) if not kept else []
                yield dict(site=i.a, caller=a, callee=c, kept=kept, anomaly=anomaly, reload=rel, frame=frame,
                           leaf=not self.callees[c] and not self.funcs[c].indirect and not self.funcs[c].imports,
                           samescc=self.scc_of[a] == self.scc_of[c])


def regs(mask_or_dict):
    return ','.join(n for b, n in ((1, 'eax'), (2, 'ecx'), (4, 'edx')) if b in mask_or_dict)


def main(argv):
    out = ui.OUT
    if '--out' in argv:
        out = argv[argv.index('--out') + 1]
    os.makedirs(out, exist_ok=True)
    an = Analysis()
    funcs = an.funcs
    if '--func' in argv or '--site' in argv:
        want = argv[argv.index('--func') + 1] if '--func' in argv else None
        site = int(argv[argv.index('--site') + 1], 16) if '--site' in argv else None
        for s in an.sites():
            if (want and funcs[s['caller']].name == want) or s['site'] == site:
                c = funcs[s['callee']]
                print('%08x %s -> %08x %s  writes(opt) %s  uses %s' % (
                    s['site'], funcs[s['caller']].name, c.a, c.name, ui.regmask_names(an.wopt[c.a]),
                    ui.regmask_names(an.uses[c.a])))
                for b, (how, at, through) in s['kept'].items():
                    print('     KEPT %s: %s at %08x%s' % (regs({b: 1}), how, at,
                                                          ' through ' + ','.join(funcs[t].name for t in through) if through else ''))
                for r in s['reload']:
                    print('     RELOAD %s: %s%s' % (r[0], r[1], ' (leaf callee)' if s['leaf'] else ''))
                for b, (how, at, through) in s['anomaly'].items():
                    print('     ANOMALY ecx %s at %08x' % (how, at))
        return 0
    rows = list(an.sites())
    pairs = {}
    with open(os.path.join(out, 'call_sites.tsv'), 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('site\tcaller\tcaller_name\tcallee\tcallee_name\tevidence\treg\twitness\tcallee_below\tleaf\n')
        for s in rows:
            key = (s['caller'], s['callee'])
            p = pairs.setdefault(key, dict(sites=0, kept=0, reload=0, reload_leaf=0, anomaly=0, frame=s['frame'],
                                           samescc=s['samescc']))
            p['sites'] += 1
            ev = []
            if s['kept']:
                p['kept'] += 1
                w = '; '.join('%s %s@%08x' % (regs({b: 1}), how, at) for b, (how, at, _) in sorted(s['kept'].items()))
                ev.append(('KEPT', regs(s['kept']), w))
            if s['reload'] and not s['frame']:
                p['reload'] += 1
                p['reload_leaf'] += 1 if s['leaf'] else 0
                ev.append(('RELOAD', ','.join(r[0] for r in s['reload']), '; '.join(r[1] for r in s['reload'])))
            if s['anomaly']:
                p['anomaly'] += 1
                ev.append(('ANOMALY', 'ecx', '%s@%08x' % list(s['anomaly'].values())[0][:2]))
            for kind, rg, w in ev:
                fh.write('%08x\t%08x\t%s\t%08x\t%s\t%s\t%s\t%s\t%s\t%s\n' % (
                    s['site'], s['caller'], funcs[s['caller']].name, s['callee'], funcs[s['callee']].name, kind, rg, w,
                    'yes' if s['callee'] < s['caller'] else 'NO', 'leaf' if s['leaf'] else ''))
    with open(os.path.join(out, 'pairs.tsv'), 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('caller\tcaller_name\tcallee\tcallee_name\tsites\tkept\treload\treload_leaf\tanomaly\tcallee_below\tsame_cycle\n')
        for (a, c), p in sorted(pairs.items()):
            fh.write('%08x\t%s\t%08x\t%s\t%d\t%d\t%d\t%d\t%d\t%s\t%s\n' % (
                a, funcs[a].name, c, funcs[c].name, p['sites'], p['kept'], p['reload'], p['reload_leaf'], p['anomaly'],
                'yes' if c < a else 'NO', 'yes' if p['samescc'] else ''))
    n = len(rows)
    kept = [s for s in rows if s['kept']]
    rel = [s for s in rows if s['reload'] and not s['frame']]
    print('%d functions, %d direct call sites, %d caller/callee pairs' % (len(funcs), n, len(pairs)))
    print('call cycles (SCC > 1): %d, holding %d functions' % (
        sum(1 for c in an.sccs if len(c) > 1), sum(len(c) for c in an.sccs if len(c) > 1)))
    print('callee below caller: %d sites (%.1f%%)' % (sum(1 for s in rows if s['callee'] < s['caller']),
                                                     100.0 * sum(1 for s in rows if s['callee'] < s['caller']) / n))
    print('KEPT sites: %d in %d pairs; callee below caller in %d, above in %d' % (
        len(kept), sum(1 for p in pairs.values() if p['kept']),
        sum(1 for s in kept if s['callee'] < s['caller']), sum(1 for s in kept if s['callee'] > s['caller'])))
    byreg = {}
    for s in kept:
        for b in s['kept']:
            byreg[regs({b: 1})] = byreg.get(regs({b: 1}), 0) + 1
    print('   by register: %s' % ', '.join('%s %d' % kv for kv in sorted(byreg.items())))
    print('RELOAD sites: %d in %d pairs (leaf callee: %d sites); callee below caller in %d, above in %d' % (
        len(rel), sum(1 for p in pairs.values() if p['reload']), sum(1 for s in rel if s['leaf']),
        sum(1 for s in rel if s['callee'] < s['caller']), sum(1 for s in rel if s['callee'] > s['caller'])))
    both = [(k, p) for k, p in pairs.items() if p['kept'] and p['reload']]
    print('pairs with both KEPT and RELOAD sites (RELOAD false positives): %d of %d pairs with RELOAD' % (
        len(both), sum(1 for p in pairs.values() if p['reload'])))
    print('ANOMALY sites (ecx read after a callee that writes ecx itself): %d' % sum(1 for s in rows if s['anomaly']))
    print('wrote %s and pairs.tsv' % os.path.join(out, 'call_sites.tsv'))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
