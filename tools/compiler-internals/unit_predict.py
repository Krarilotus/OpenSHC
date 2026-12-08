#!/usr/bin/env python
"""Check the image-derived unit evidence against what the project has already measured by hand.

    python tools/compiler-internals/unit_predict.py [--out DIR] [-v]

 A  status lines that say a function needs OPENSHC_FUNCTION_VISIBILITY_UNITS (or /GL, or an active callee):
    the image must show a KEPT call site in that function.
 B  cmake/function-visibility.txt: every caller -> callee entry was found by a matching experiment. The pair must
    be a KEPT pair (or lie inside one proven span), and must never cross a boundary the image requires.
 C  cmake/compiler-flags-gl.txt: every direct call between two listed files gives the caller sight of the callee
    under /GL. Calls the image proves (KEPT), calls the image forbids (RELOAD, or an upward call) and the rest.
 D  the other direction: KEPT pairs that neither list grants (callers that cannot match in any current build).

Writes visibility-needed.tsv (every KEPT pair with its coverage by the two hand lists) and
visibility-forbidden.tsv (every pair where the original's caller demonstrably did not know the callee).
"""
import collections
import io
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unit_build                                                                              # noqa: E402
import unit_evidence as ue                                                                     # noqa: E402
import unit_image as ui                                                                        # noqa: E402
import unit_map                                                                                # noqa: E402

ROOT = ui.ROOT


def manifest():
    """[(caller qualified name, [callee names])] from cmake/function-visibility.txt."""
    entries, cur = [], None
    for line in io.open(os.path.join(ROOT, 'cmake', 'function-visibility.txt'), encoding='utf-8'):
        if not line.strip():
            continue
        if line.startswith((' ', '\t')):
            cur[1].append(line.strip())
        else:
            cur = (line.strip(), [])
            entries.append(cur)
    return entries


def main(argv):
    out = argv[argv.index('--out') + 1] if '--out' in argv else ui.OUT
    verbose = '-v' in argv
    um = unit_map.UnitMap()
    funcs, an = um.funcs, um.an
    # qualified name -> address: "<...>::Class::name" from the resolvers
    by_tail = collections.defaultdict(list)
    for a, f in funcs.items():
        if f.known:
            by_tail[(f.cls.split('::')[-1], f.name)].append(a)
            by_tail[(None, f.name)].append(a)

    def addr(q):
        parts = q.split('::')
        hits = by_tail.get((parts[-2] if len(parts) > 1 else None, parts[-1])) or by_tail.get((None, parts[-1])) or []
        return hits[0] if len(set(hits)) == 1 else None

    kept_pairs = collections.Counter()
    kept_tree = {}
    for lo, hi, site, caller, callee in um.kept:
        kept_pairs[(caller, callee)] += 1
        kept_tree.setdefault(caller, set()).update(an.tree(callee))
    kept_callers = set(c for c, _ in kept_pairs)
    rel_pairs = set()
    for s in um.sites:
        if s['reload'] and not s['frame'] and s['callee'] < ue.GAME_END:
            rel_pairs.add((s['caller'], s['callee']))

    # ---- A
    st = unit_build.status()
    print('== A. status lines on main that name a visibility dependency ==')
    pat = re.compile(r'VISIBILITY_UNITS|/GL|GL optimization|requires? (the )?(used|called) function|needs LowLevelMemory|'
                     r'requires called function', re.I)
    rows = [(a, p, r) for a, (p, r) in sorted(st.items()) if pat.search(r) and a in funcs and a < ue.GAME_END]
    hit = [x for x in rows if x[0] in kept_callers]
    print('%d such functions; %d of them have a KEPT call site in the image' % (len(rows), len(hit)))
    for a, p, r in rows:
        if a not in kept_callers or verbose:
            print('   %s %08x %5.1f %-38s %s' % ('ok ' if a in kept_callers else 'NO ', a, p, funcs[a].name[:38], r[:80]))

    # ---- B
    print()
    print('== B. cmake/function-visibility.txt ==')
    ents = manifest()
    npairs = same = keptn = intree = cross = unknown = neutral = 0
    listed = set()
    bad = []
    for caller, callees in ents:
        ca = addr(caller)
        for c in callees:
            da = addr(c)
            npairs += 1
            if ca is None or da is None:
                unknown += 1
                continue
            listed.add((ca, da))
            if (ca, da) in kept_pairs:
                keptn += 1
            elif da in kept_tree.get(ca, ()):
                intree += 1
            elif um.inside(ca, da):
                same += 1
            elif um.unit_of.get(ca) != um.unit_of.get(da) or (ca, da) in rel_pairs:
                cross += 1
                bad.append((ca, da))
            else:
                neutral += 1
    print('%d caller -> callee entries (%d callers); names not resolved to one address: %d' % (npairs, len(ents), unknown))
    print('   %4d  the image shows the caller keeping a register across that very call (KEPT pair)' % keptn)
    print('   %4d  the callee is in the call tree of a KEPT callee of that caller (needed for the same reason)' % intree)
    print('   %4d  both in one proven span, no register kept at this pair (harmless: same unit)' % same)
    print('   %4d  same unit of the minimal map, outside the proven spans (not decided by the image)' % neutral)
    print('   %4d  the image puts caller and callee in different units' % cross)
    for ca, da in bad:
        print('         %08x %s -> %08x %s%s' % (ca, funcs[ca].name, da, funcs[da].name,
                                              '  (RELOAD site)' if (ca, da) in rel_pairs else ''))

    # ---- C
    print()
    print('== C. cmake/compiler-flags-gl.txt ==')
    src = unit_build.sources()
    gl_files = [l.strip() for l in io.open(os.path.join(ROOT, 'cmake', 'compiler-flags-gl.txt'), encoding='utf-8')
                if l.strip() and not l.startswith('#')]
    gl = set(a for f in gl_files for a in src.get(f, ()))
    print('%d files, %d functions with a source on main' % (len(gl_files), len(gl)))
    c_kept = c_rel = c_up = c_same = c_other = 0
    harm = []
    gl_pairs = set()
    for a in sorted(gl):
        f = funcs.get(a)
        if f is None:
            continue
        for d in set(t for _, t in f.calls + f.tails):
            if d in gl and d != a:
                gl_pairs.add((a, d))
                if (a, d) in kept_pairs or d in kept_tree.get(a, ()):
                    c_kept += 1
                elif (a, d) in rel_pairs:
                    c_rel += 1
                    harm.append((a, d, 'RELOAD'))
                elif d > a and an.scc_of[a] != an.scc_of[d]:
                    c_up += 1
                    harm.append((a, d, 'callee above caller'))
                elif um.inside(a, d):
                    c_same += 1
                else:
                    c_other += 1
    print('direct calls between two listed functions: %d' % len(gl_pairs))
    print('   %4d  KEPT in the image (the entry is needed)' % c_kept)
    print('   %4d  same proven span, nothing kept (harmless)' % c_same)
    print('   %4d  not decided by the image' % c_other)
    print('   %4d  the original did NOT know the callee (/GL shows our caller a callee of another unit):' % (c_rel + c_up))
    for a, d, why in harm:
        print('         %08x %-42s -> %08x %-42s %s' % (a, funcs[a].name[:42], d, funcs[d].name[:42], why))

    # ---- D
    print()
    print('== D. KEPT pairs against the two lists ==')
    have_src = set(a for addrs in src.values() for a in addrs)
    n = len(kept_pairs)
    in_vis = sum(1 for p in kept_pairs if p in listed)
    in_gl = sum(1 for p in kept_pairs if p in gl_pairs and p not in listed)
    nosrc = sum(1 for (c, d) in kept_pairs if c not in have_src or d not in have_src)
    missing = [(c, d) for (c, d) in kept_pairs if (c, d) not in listed and (c, d) not in gl_pairs
               and c in have_src and d in have_src]
    print('%d KEPT pairs: %d in function-visibility.txt, %d more granted by /GL on both files, '
          '%d with caller or callee not on main, %d granted by neither list' % (n, in_vis, in_gl, nosrc, len(missing)))
    below = [(c, d) for c, d in missing if st.get(c, (0, ''))[0] < 100]
    print('   of the %d ungranted pairs, the caller is below 100%% on main in %d' % (len(missing), len(below)))
    for c, d in sorted(missing)[:400 if verbose else 25]:
        print('      %08x %5.1f %-40s -> %08x %s' % (c, st.get(c, (0, ''))[0], funcs[c].name[:40], d, funcs[d].name))
    os.makedirs(out, exist_ok=True)
    with io.open(os.path.join(out, 'visibility-needed.tsv'), 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('caller\tcaller_name\tcallee\tcallee_name\tkept_sites\tcallee_tree\tin_visibility_txt\tboth_on_gl_list\t'
                 'caller_pct_main\tcaller_on_main\tcallee_on_main\n')
        for (c, d), k in sorted(kept_pairs.items()):
            fh.write('%08x\t%s\t%08x\t%s\t%d\t%s\t%s\t%s\t%.1f\t%s\t%s\n' % (
                c, funcs[c].name, d, funcs[d].name, k, ' '.join('%08x' % t for t in sorted(an.tree(d)) if t != d),
                'yes' if (c, d) in listed else '', 'yes' if (c, d) in gl_pairs else '', st.get(c, (0, ''))[0],
                'yes' if c in have_src else '', 'yes' if d in have_src else ''))
    with io.open(os.path.join(out, 'visibility-forbidden.tsv'), 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('caller\tcaller_name\tcallee\tcallee_name\tevidence\tin_visibility_txt\tboth_on_gl_list\n')
        for (c, d) in sorted(rel_pairs):
            fh.write('%08x\t%s\t%08x\t%s\tRELOAD%s\t%s\t%s\n' % (
                c, funcs[c].name, d, funcs[d].name, ' (callee above caller)' if d > c else '',
                'yes' if (c, d) in listed else '', 'yes' if (c, d) in gl_pairs else ''))
    print('wrote visibility-needed.tsv and visibility-forbidden.tsv to %s' % out)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
