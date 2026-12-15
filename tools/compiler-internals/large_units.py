#!/usr/bin/env python
"""Write a variant of cmake/function-visibility.txt with fewer, larger units, for build-time experiments.

    python tools/compiler-internals/large_units.py N OUT.txt [--outside M] [--exclude FILE ...]

The proven spans of the committed manifest are merged, in address order, into N large units, every span whole inside
one of them. The split minimises the largest unit (in source lines of the members' .cpp), so with N = 1 every span is
in one unit. The committed manifest is copied unchanged and a section is appended that joins the spans: per large
unit, the first span's caller with the callers of the other spans indented below it. cmake/function-visibility-units.py
forms its groups as unions, so this joins the spans, and whatever the hand-written entries already join to them, into
one group each.

--outside M   also put the files in no group (the single files of the build list that have a FUNCTION marker) into M
              address-order chunks, one entry each. Header functions (`inline` lines) and files whose function names
              are all defined in other files too (a manifest name would be ambiguous) stay single.
--exclude F   leave the repo-relative source F out of the spans and the joins, so it builds as a single file (for a
              name clash between files that never shared a unit).

Reads cmake/openshc-sources.txt.local (the build list) and cmake/function-visibility.txt. Prints the large units with
their spans, member files and lines. The generator's check for clashing internal names runs at configure time; to see
it first: python cmake/function-visibility-units.py ROOT OUT.txt SOURCES_LIST OUT_DIR. Build with the variant by
configuring with -DOPENSHC_FUNCTION_VISIBILITY_MANIFEST=OUT.txt (and back with the committed file).

Used for the large-unit builds of discussion #570: L1 = 4 units, L2 = 1 unit, L3 = 4 units plus --outside 6.
"""
import importlib.util
import io
import os
import re
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))


def load_units_module():
    spec = importlib.util.spec_from_file_location(
        'function_visibility_units', os.path.join(ROOT, 'cmake', 'function-visibility-units.py'))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def partition(sizes, n):
    """Split the list of sizes into n contiguous runs minimising the largest run; returns [(start, end)]."""
    pre = [0]
    for x in sizes:
        pre.append(pre[-1] + x)
    inf = float('inf')
    best = [[inf] * (len(sizes) + 1) for _ in range(n + 1)]
    cut = [[0] * (len(sizes) + 1) for _ in range(n + 1)]
    best[0][0] = 0
    for k in range(1, n + 1):
        for j in range(1, len(sizes) + 1):
            for i in range(k - 1, j):
                v = max(best[k - 1][i], pre[j] - pre[i])
                if v < best[k][j]:
                    best[k][j], cut[k][j] = v, i
    bounds, j = [], len(sizes)
    for k in range(n, 0, -1):
        i = cut[k][j]
        bounds.append((i, j))
        j = i
    return list(reversed(bounds))


def main(argv):
    if len(argv) < 2:
        sys.exit(__doc__)
    n_units, out_path = int(argv[0]), argv[1]
    outside, excludes = 0, set()
    i = 2
    while i < len(argv):
        if argv[i] == '--outside':
            outside = int(argv[i + 1])
        elif argv[i] == '--exclude':
            excludes.add(argv[i + 1].replace('\\', '/'))
        else:
            sys.exit('unknown argument ' + argv[i])
        i += 2
    os.chdir(ROOT)
    fvu = load_units_module()

    sources = [l.strip() for l in io.open('cmake/openshc-sources.txt.local', encoding='utf-8') if l.strip()]
    name_file, file_lines, file_addr, name_count, file_names = {}, {}, {}, {}, {}
    for f in sources:
        text = fvu.read(f)
        file_lines[f] = text.count('\n')
        for addr, name, _ in fvu.marked_functions(text):
            name_file.setdefault(name, f)
            name_count[name] = name_count.get(name, 0) + 1
            file_names.setdefault(f, []).append(name)
            file_addr[f] = min(file_addr.get(f, 1 << 32), addr if isinstance(addr, int) else int(addr, 16))

    manifest = io.open('cmake/function-visibility.txt', encoding='utf-8').read()
    spans, cur, section = [], None, None
    for line in manifest.splitlines():
        if line.startswith('# =='):
            section = line
            continue
        if section is None or 'proven spans' not in section:
            continue
        m = re.match(r'# span (\d+):', line)
        if m:
            cur = {'span': int(m.group(1)), 'names': []}
            spans.append(cur)
        elif cur is not None and line.strip() and not line.startswith('#'):
            cur['names'].append(line.strip())
    for s in spans:
        s['files'] = sorted(set(name_file[n] for n in s['names'] if n in name_file and name_file[n] not in excludes))
        s['lines'] = sum(file_lines[f] for f in s['files'])
        s['first'] = next((n for n in s['names'] if n in name_file and name_file[n] not in excludes), None)

    body = manifest.rstrip('\n')
    if excludes:
        ex_names = set(n for n, f in name_file.items() if f in excludes)
        body = '\n'.join(l for l in body.splitlines() if l.strip() not in ex_names)
    out = [body, '', '# == variant: %d large units of whole proven spans (address order), by '
                     'tools/compiler-internals/large_units.py' % n_units]
    for k, (a, b) in enumerate(partition([s['lines'] for s in spans], n_units)):
        chunk = spans[a:b]
        firsts = [s['first'] for s in chunk if s['first']]
        print('unit %d: spans %s, %d files, %d lines' % (k + 1, ','.join(str(s['span']) for s in chunk),
                                                        sum(len(s['files']) for s in chunk),
                                                        sum(s['lines'] for s in chunk)))
        if len(firsts) > 1:
            out.append('# large unit %d: spans %s' % (k + 1, ', '.join(str(s['span']) for s in chunk)))
            out.append(firsts[0])
            out.extend('    ' + f for f in firsts[1:])

    if outside:
        in_groups = set(name_file[t] for t in (l.strip() for l in '\n'.join(out).splitlines())
                        if t and not t.startswith('#') and not t.startswith('inline') and t in name_file)
        unique = dict((f, sorted(n for n in ns if name_count[n] == 1)) for f, ns in file_names.items())
        for l in manifest.splitlines():
            if l.strip().startswith('inline ') and l.split()[-1] in name_file:
                unique[name_file[l.split()[-1]]] = []
        skipped = [f for f in sources if f in file_addr and f not in in_groups and not unique.get(f)]
        if skipped:
            print('outside: %d files stay single: %s' % (len(skipped), ', '.join(skipped)))
        rest = [f for _, f in sorted((file_addr[f], f) for f in sources if f in file_addr and f not in in_groups
                                     and f not in excludes and unique.get(f))]
        size = (len(rest) + outside - 1) // outside
        out.append('# == variant: the %d files outside the groups in %d address-order chunks' % (len(rest), outside))
        for k in range(outside):
            part = rest[k * size:(k + 1) * size]
            if len(part) < 2:
                continue
            print('outside chunk %d: %d files, %d lines' % (k + 1, len(part), sum(file_lines[f] for f in part)))
            out.append('# outside chunk %d' % (k + 1))
            out.append(unique[part[0]][0])
            out.extend('    ' + unique[f][0] for f in part[1:])

    io.open(out_path, 'w', encoding='utf-8', newline='\n').write('\n'.join(out) + '\n')
    print('written %s' % out_path)


if __name__ == '__main__':
    main(sys.argv[1:])
