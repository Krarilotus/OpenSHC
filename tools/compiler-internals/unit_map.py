#!/usr/bin/env python
"""Reconstruct the original's translation units from the image, as far as the image proves them.

    python tools/compiler-internals/unit_map.py [--out DIR] [--strings] [-v]

Evidence (see unit_evidence.py for how each call site is classified):

  SAME   a KEPT call site: caller, callee and the callee's whole direct call tree were one unit. Units are
         contiguous in the image (order_probe.py), so everything from the lowest tree member up to the caller is
         in that unit. Overlapping spans merge into "proven spans".
  DIFF   an upward call (callee above its caller, not a member of the same call cycle): c2 emits a unit
         bottom-up (CgBottomUpOrder, emit_order_probe.py), so at least one unit boundary lies in (caller, callee].
  DIFF*  a RELOAD site with the callee below the caller: the caller did not know the callee, so a boundary lies
         in (callee, caller] - unless the callee was an `inline` function, which never gets a register record.

Output
  unit-map.tsv     one row per game function: address, name, class, unit id of the *minimal* map (fewest units
                   that satisfy every SAME and DIFF), proven span id (0 = not in one), and its evidence.
  unit-bounds.tsv  one row per boundary of the minimal map: the address chosen, the window of function starts it
                   could sit at without breaking any evidence, and how many DIFF intervals only it explains.
  unit-spans.tsv   the proven spans.

The minimal map is a lower bound on the number of units, not a claim that the original had that few: a boundary
that no upward call and no RELOAD crosses leaves no trace. `--strings` prints the string-literal check (c2 emits
pooled literals in function emission order, so their .rdata order must follow the function addresses).
"""
import collections
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unit_evidence as ue                                                                     # noqa: E402
import unit_image as ui                                                                        # noqa: E402

GAME_END = ue.GAME_END


class UnitMap(object):
    def __init__(self, an=None):
        self.an = an or ue.Analysis()
        an = self.an
        self.funcs = an.funcs
        self.G = [a for a in an.order if a < GAME_END]
        self.idx = dict((a, i) for i, a in enumerate(self.G))
        self.sites = list(an.sites())
        self._same()
        self._diff()
        self._minimal()

    # ------------------------------------------------------------------ evidence
    def _same(self):
        self.kept = []                      # (lo, hi, site, caller, callee)
        for s in self.sites:
            if s['kept'] and s['callee'] < GAME_END:
                tree = self.an.tree(s['callee'])
                self.kept.append((min(tree), s['caller'], s['site'], s['caller'], s['callee']))
        spans = sorted((lo, hi) for lo, hi, _, _, _ in self.kept)
        merged = []
        for lo, hi in spans:
            if merged and lo <= merged[-1][1]:
                merged[-1][1] = max(merged[-1][1], hi)
            else:
                merged.append([lo, hi])
        self.spans = [(lo, hi) for lo, hi in merged]
        self.span_of = {}
        for k, (lo, hi) in enumerate(self.spans):
            for a in self.G[self.idx[lo]:self.idx[hi] + 1]:
                self.span_of[a] = k + 1

    def _diff(self):
        an, idx = self.an, self.idx
        up = collections.Counter()
        for a in self.G:
            f = self.funcs[a]
            for _, t in f.calls + f.tails:
                if t in idx and t > a and an.scc_of[a] != an.scc_of[t]:
                    up[(a, t)] += 1
        self.up = up                          # boundary in (a, t]
        rel = collections.Counter()
        for s in self.sites:
            if s['reload'] and not s['frame'] and s['callee'] < s['caller'] and s['callee'] in idx:
                rel[(s['callee'], s['caller'])] += 1
        self.rel = rel                        # boundary in (callee, caller]
        self.contradictions = [(a, t, 'up') for a, t in up if self.inside(a, t)] + \
                              [(a, t, 'reload') for a, t in rel if self.inside(a, t)]

    def inside(self, a, b):
        """a and b in one proven span."""
        k = self.span_of.get(a)
        return k is not None and k == self.span_of.get(b)

    def allowed(self, p):
        """May a unit start at function p? Not when p and its predecessor are in one proven span."""
        i = self.idx[p]
        return i > 0 and not self.inside(self.G[i - 1], p)

    # ------------------------------------------------------------------ fewest units
    def _minimal(self):
        G, idx = self.G, self.idx
        ivs = sorted(set(list(self.up) + list(self.rel)), key=lambda x: (x[1], x[0]))
        cuts = []
        for a, t in ivs:
            if cuts and cuts[-1] > a:
                continue                        # the last cut already lies in (a, t]
            p = t
            while p > a and not self.allowed(p):
                p = G[idx[p] - 1]
            if p <= a:
                continue                        # a contradiction, reported apart
            cuts.append(p)
        self.cuts = cuts
        # the window of each cut: positions that keep every interval stabbed while the other cuts stay
        self.windows = []
        for k, c in enumerate(cuts):
            prev = cuts[k - 1] if k else 0
            nxt = cuts[k + 1] if k + 1 < len(cuts) else 1 << 32
            lo, hi, n = prev, nxt - 1, 0
            for a, t in ivs:
                if a < c <= t and not (a < prev <= t) and not (a < nxt <= t):
                    lo, hi, n = max(lo, a), min(hi, t), n + 1
            cand = [p for p in G[idx[c] - 0:] if p <= hi and self.allowed(p)] if False else \
                [p for p in G if lo < p <= hi and self.allowed(p)]
            self.windows.append((c, lo, hi, n, cand))
        self.unit_of = {}
        u = 1
        ci = 0
        for a in G:
            while ci < len(cuts) and cuts[ci] <= a:
                ci += 1
                u += 1
            self.unit_of[a] = u

    # ------------------------------------------------------------------ reports
    def classes(self, members, top=5):
        c = collections.Counter(self.funcs[a].cls.replace('OpenSHC::', '') for a in members)
        return ', '.join('%s x%d' % kv for kv in c.most_common(top))

    def write(self, out):
        funcs, G, idx = self.funcs, self.G, self.idx
        ev = collections.defaultdict(lambda: collections.Counter())
        for lo, hi, site, caller, callee in self.kept:
            ev[caller]['keeps a register across %d call(s) to unit-mates' % 1] += 1
            ev[callee]['kept-callee'] += 1
        for (a, t), n in self.up.items():
            ev[a]['up'] += n
        for (c, a), n in self.rel.items():
            ev[a]['reload'] += n
        nkept_caller = collections.Counter(c for _, _, _, c, _ in self.kept)
        nkept_callee = collections.Counter(c for _, _, _, _, c in self.kept)
        nup = collections.Counter()
        for (a, t), n in self.up.items():
            nup[a] += n
        nrel = collections.Counter()
        for (c, a), n in self.rel.items():
            nrel[a] += n
        cutset = set(self.cuts)
        with open(os.path.join(out, 'unit-map.tsv'), 'w', encoding='utf-8', newline='\n') as fh:
            fh.write('address\tname\tclass\tsize\tunit\tproven_span\tunit_start\tkept_as_caller\tkept_as_callee\t'
                     'upward_calls\treload_sites\tevidence\n')
            for a in G:
                f = funcs[a]
                sp = self.span_of.get(a, 0)
                if sp:
                    note = 'proven: inside span %d (%08x-%08x)' % (sp, self.spans[sp - 1][0], self.spans[sp - 1][1])
                else:
                    note = 'unit by position only: between proven spans, no register evidence'
                fh.write('%08x\t%s\t%s\t%d\t%d\t%d\t%s\t%d\t%d\t%d\t%d\t%s\n' % (
                    a, f.name, f.cls, f.end - f.a, self.unit_of[a], sp, 'start' if a in cutset else '',
                    nkept_caller[a], nkept_callee[a], nup[a], nrel[a], note))
        with open(os.path.join(out, 'unit-spans.tsv'), 'w', encoding='utf-8', newline='\n') as fh:
            fh.write('span\tfirst\tlast\tfunctions\tbytes\tkept_sites\tfirst_name\tlast_name\tclasses\n')
            for k, (lo, hi) in enumerate(self.spans):
                m = G[idx[lo]:idx[hi] + 1]
                n = sum(1 for x in self.kept if lo <= x[0] and x[1] <= hi)
                fh.write('%d\t%08x\t%08x\t%d\t%d\t%d\t%s\t%s\t%s\n' % (
                    k + 1, lo, hi, len(m), funcs[hi].end - lo, n, funcs[lo].name, funcs[hi].name, self.classes(m)))
        with open(os.path.join(out, 'unit-bounds.tsv'), 'w', encoding='utf-8', newline='\n') as fh:
            fh.write('boundary\tfunction\twindow_after\twindow_upto\tcandidate_starts\tintervals_only_this_explains\n')
            for c, lo, hi, n, cand in self.windows:
                fh.write('%08x\t%s\t%08x\t%08x\t%d\t%d\n' % (c, funcs[c].name, lo, hi, len(cand), n))

    def report(self, verbose=False):
        funcs, G, idx = self.funcs, self.G, self.idx
        named = sum(1 for a in G if funcs[a].known)
        print('game code %08x-%08x: %d functions (%d with a resolver name)' % (G[0], GAME_END, len(G), named))
        print('SAME  %d KEPT sites (%d caller/callee pairs) -> %d proven spans holding %d functions (%.0f%%)' % (
            len(self.kept), len(set((c, d) for _, _, _, c, d in self.kept)), len(self.spans), len(self.span_of),
            100.0 * len(self.span_of) / len(G)))
        print('DIFF  %d upward call pairs (%d sites), %d RELOAD pairs with the callee below the caller' % (
            len(self.up), sum(self.up.values()), len(self.rel)))
        dn = collections.Counter()
        for a in G:
            f = funcs[a]
            for _, t in f.calls + f.tails:
                if t in idx and t < a and self.inside(t, a):
                    dn[(a, t)] += 1
        print('      inside proven spans: %d downward call pairs, %d upward, %d RELOAD  (contradictions: %d)' % (
            len(dn), sum(1 for x in self.contradictions if x[2] == 'up'),
            sum(1 for x in self.contradictions if x[2] == 'reload'), len(self.contradictions)))
        tot_up_pairs = len(self.up)
        both = sum(1 for a, t in self.up if a in self.span_of and t in self.span_of)
        print('      upward pairs with both ends in some proven span: %d of %d (all cross from one span to another)' % (
            both, tot_up_pairs))
        for a, t, kind in self.contradictions[:20]:
            print('      CONTRADICTION %s %08x %s -> %08x %s' % (kind, a, funcs[a].name, t, funcs[t].name))
        print('fewest units that satisfy all of it: %d (%d boundaries)' % (len(self.cuts) + 1, len(self.cuts)))
        print()
        print('%-4s %-17s %5s %6s  %-6s %s' % ('unit', 'range', 'fn', 'proven', 'window', 'classes (largest)'))
        bounds = [G[0]] + self.cuts + [None]
        for u in range(len(self.cuts) + 1):
            lo = bounds[u]
            m = [a for a in G if self.unit_of[a] == u + 1]
            pv = sum(1 for a in m if a in self.span_of)
            w = ''
            if u:
                w = '%d' % len(self.windows[u - 1][4])
            print('%-4d %08x-%08x %5d %5.0f%%  %-6s %s' % (u + 1, m[0], m[-1], len(m), 100.0 * pv / len(m), w,
                                                         self.classes(m)))
        print()
        print('window = number of function starts the boundary in front of that unit could sit at instead')
        if verbose:
            print()
            for k, (lo, hi) in enumerate(self.spans):
                m = G[idx[lo]:idx[hi] + 1]
                print('span %2d %08x-%08x %4d fn  %s' % (k + 1, lo, hi, len(m), self.classes(m, 4)))


def strings_check(um):
    """Pooled string literals: .rdata order against the address of the first function that uses each."""
    funcs, img = um.funcs, um.an.img
    users = collections.defaultdict(set)
    for a in um.an.order:
        for i in funcs[a].insns:
            for v, how in i.refs:
                if how == 'i' and img.rdata_lo <= v < img.rdata_hi:
                    users[v].add(a)

    def is_str(v):
        b = img.bytes(v, 64)
        n = 0
        while n < len(b) and 32 <= b[n] < 127:
            n += 1
        if 2 <= n < len(b) and b[n] == 0:
            return True
        n = 0
        while n + 1 < len(b) and 32 <= b[n] < 127 and b[n + 1] == 0:
            n += 2
        return n >= 4 and b[n:n + 2] == b'\0\0'
    table = set()
    for name in ('.rdata', '.data'):
        a, vs, rs, ro = img.sections[name]
        blob = img.d[ro:ro + rs]
        for i in range(0, len(blob) - 3, 4):
            v = struct.unpack_from('<I', blob, i)[0]
            if img.rdata_lo <= v < img.rdata_hi:
                table.add(v)
    seq = [(v, min(u)) for v, u in sorted(users.items()) if is_str(v) and min(u) < GAME_END]
    plain = [(v, u) for v, u in seq if v not in table]
    # longest non-decreasing subsequence = strings that are in function order
    import bisect
    tails = []
    for _, u in plain:
        k = bisect.bisect_right(tails, u)
        if k == len(tails):
            tails.append(u)
        else:
            tails[k] = u
    out = [(v, u) for k, (v, u) in enumerate(plain)
           if (k and plain[k - 1][1] > u) or (k + 1 < len(plain) and plain[k + 1][1] < u)]
    print('string literals referenced by game code: %d; also referenced from a data table (skipped): %d' % (
        len(seq), len(seq) - len(plain)))
    print('in .rdata order, %d of the remaining %d follow the address order of their first user' % (
        len(tails), len(plain)))
    for v, u in out:
        print('   %08x first used by %08x %s  %r' % (v, u, funcs[u].name, img.bytes(v, 24)))


def main(argv):
    out = ui.OUT
    if '--out' in argv:
        out = argv[argv.index('--out') + 1]
    os.makedirs(out, exist_ok=True)
    um = UnitMap()
    if '--strings' in argv:
        strings_check(um)
        return 0
    um.report('-v' in argv)
    um.write(out)
    print('wrote unit-map.tsv, unit-spans.tsv, unit-bounds.tsv to %s' % out)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
