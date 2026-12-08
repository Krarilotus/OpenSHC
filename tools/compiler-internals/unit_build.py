#!/usr/bin/env python
"""Build the reimplemented functions grouped as the original's translation units, and measure every member.

    unit_build.py plan   MODE [--units 1,15,18]            what would be built
    unit_build.py apply  MODE [--units ...] [--flip finished|all]
                                                           write the wrappers, the build list and the resolver flags
    unit_build.py snap   OUT.json                          run reccmp and store {address: [match, normalized]}
    unit_build.py table  LABEL=SNAP.json ... [--units ...] [--changed] [--tsv OUT.tsv]
                                                           per-function comparison of snapshots and main's status

MODE   proven    one wrapper per proven span of unit-map.tsv (every visibility it grants is proven by the image)
       minimal   one wrapper per unit of the minimal map (fewest units the image allows)
       single    the same member files, each as its own translation unit (the default build of that set)

A wrapper is a .cpp under build-RelWithDebInfo/unit-wrappers/ that #includes the member files in address order;
no /GL anywhere (the wrappers are not in cmake/compiler-flags-gl.txt). `apply` writes
cmake/openshc-sources.txt.local (never committed) and sets the MACRO_FUNCTION_RESOLVER flags of exactly the
compiled functions - with `--flip finished` (default) only of those main records at 100% - starting from the
committed .func.hpp files. Then build and measure:

    python tools/reimplementation-helper/batch/build_parallel.py -j 3
    python tools/compiler-internals/unit_build.py snap D:/Downloads/openshc-design/snap_proven.json

`single` honours cmake/compiler-flags-gl.txt and, when the build directory was configured with
-DOPENSHC_FUNCTION_VISIBILITY_UNITS=ON, cmake/function-visibility.txt: that is how the default build and the
hand-listed visibility build of the same member set are measured.

A member whose internal-linkage names clash with an earlier member of its wrapper is left out of the wrapper
and compiled on its own (listed by `plan`).
"""
import collections
import glob
import importlib.util
import io
import json
import os
import re
import subprocess
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
OUT = os.environ.get('UNITMAP_DIR') or r'D:\Downloads\openshc-design'
STATUS = os.path.join(ROOT, 'status', 'addresses-SHC-3BB0A8C1.txt')
WRAP = os.path.join(ROOT, 'build-RelWithDebInfo', 'unit-wrappers')
LIST = os.path.join(ROOT, 'cmake', 'openshc-sources.txt.local')
MARK = re.compile(r'//\s*FUNCTION:\s*STRONGHOLDCRUSADER\s+(0x[0-9A-Fa-f]+)')


def read(p):
    return io.open(p, encoding='utf-8', errors='replace').read()


def sources():
    """{relative path: [addresses]} for every .cpp with a FUNCTION marker."""
    out = {}
    for p in glob.glob(os.path.join(ROOT, 'src', 'OpenSHC', '**', '*.cpp'), recursive=True):
        a = [int(x, 16) for x in MARK.findall(read(p))]
        if a:
            out[os.path.relpath(p, ROOT).replace(os.sep, '/')] = a
    return out


def status():
    """{address: (percent, remark)} from main's status file."""
    out = {}
    for line in io.open(STATUS, encoding='utf-8', errors='replace'):
        m = re.match(r'SHC_3BB0A8C1_0x([0-9A-Fa-f]+)\s*\|\s*([\d.]+)%\s*\|\s*(.*)', line)
        if m:
            out[int(m.group(1), 16)] = (float(m.group(2)), m.group(3).strip())
    return out


def unit_map():
    """{address: (unit, span, name)} from unit-map.tsv."""
    out = {}
    with io.open(os.path.join(OUT, 'unit-map.tsv'), encoding='utf-8') as fh:
        head = fh.readline().rstrip('\n').split('\t')
        for line in fh:
            r = dict(zip(head, line.rstrip('\n').split('\t')))
            out[int(r['address'], 16)] = (int(r['unit']), int(r['proven_span']), r['name'])
    return out


def groups(mode, only=None):
    """[(group id, [files in address order])] for MODE, and the list of files that straddle groups."""
    um = unit_map()
    src = sources()
    key = 1 if mode == 'proven' else 0
    if mode == 'single':
        key = 1 if '--by-span' in sys.argv else 0
    g = collections.defaultdict(list)
    straddle = []
    for f, addrs in src.items():
        ks = set(um[a][key] for a in addrs if a in um)
        if not ks:
            continue
        k = um[addrs[0]][key] if addrs[0] in um else sorted(ks)[0]
        if len(ks) > 1:
            straddle.append(f)
        if k == 0 or (only and k not in only):
            continue
        g[k].append((min(addrs), f))
    return [(k, [f for _, f in sorted(v)]) for k, v in sorted(g.items())], straddle


def clash_names():
    spec = importlib.util.spec_from_file_location(
        'fvu', os.path.join(ROOT, 'cmake', 'function-visibility-units.py'))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod.internal_names


def split_clashes(files):
    """(wrapped, alone): members whose file-scope statics clash with an earlier member build alone."""
    internal = clash_names()
    seen = {}
    wrapped, alone = [], []
    for f in files:
        names = internal(read(os.path.join(ROOT, f)))
        if any(n in seen for n in names):
            alone.append(f)
            continue
        for n in names:
            seen[n] = f
        wrapped.append(f)
    return wrapped, alone


def units_arg():
    if '--units' in sys.argv:
        return set(int(x) for x in sys.argv[sys.argv.index('--units') + 1].split(','))
    return None


def flip(addresses):
    headers = glob.glob(os.path.join(ROOT, 'src', 'OpenSHC', '**', '*.func.hpp'), recursive=True)
    subprocess.run(['git', 'checkout', '--'] + [os.path.relpath(h, ROOT).replace(os.sep, '/') for h in headers],
                   cwd=ROOT, check=True)
    want = set('0x%08X' % a for a in addresses)
    pat = re.compile(r'(MACRO_FUNCTION_RESOLVER(?:_EXT)?\((?:(?!MACRO_FUNCTION_RESOLVER).)*?),\s*false'
                     r'(\s*,\s*Address::SHC_3BB0A8C1_(0x[0-9A-Fa-f]+)\b)', re.S)
    n = 0
    for h in headers:
        text = io.open(h, encoding='utf-8').read()

        def sub(m):
            if m.group(3).upper().replace('0X', '0x') in want:
                return m.group(1) + ', true' + m.group(2)
            return m.group(0)
        new = pat.sub(sub, text)
        if new != text:
            n += len([1 for a, b in zip(pat.findall(text), pat.findall(new))]) - len(pat.findall(new))
            io.open(h, 'w', encoding='utf-8', newline='').write(new)
    return n


def cmd_plan(mode, write):
    only = units_arg()
    gs, straddle = groups(mode, only)
    st = status()
    src = sources()
    listed, compiled = [], []
    total = 0
    for k, files in gs:
        if mode == 'single':
            wrapped, alone = [], files
        else:
            wrapped, alone = split_clashes(files)
        total += len(files)
        nfn = sum(len(src[f]) for f in files)
        below = sum(1 for f in files for a in src[f] if st.get(a, (0, ''))[0] < 100)
        print('%s %-3d %4d files (%4d functions, %3d below 100%% on main)%s' % (
            'span' if mode == 'proven' else 'unit', k, len(files), nfn, below,
            '   %d built alone (name clash): %s' % (len(alone), ', '.join(os.path.basename(a) for a in alone[:6]))
            if alone and mode != 'single' else ''))
        compiled += files
        if wrapped:
            path = os.path.join(WRAP, mode, 'unit_%03d.cpp' % k)
            if write:
                os.makedirs(os.path.dirname(path), exist_ok=True)
                text = '// Generated by tools/compiler-internals/unit_build.py (%s map, group %d). Do not edit.\n' % (mode, k)
                text += ''.join('#include "%s"\n' % os.path.join(ROOT, f).replace(os.sep, '/') for f in wrapped)
                if not os.path.exists(path) or read(path) != text:
                    io.open(path, 'w', encoding='utf-8', newline='\n').write(text)
            listed.append(os.path.relpath(path, ROOT).replace(os.sep, '/'))
        listed += alone
    if straddle:
        print('files whose functions fall into more than one group (assigned by their first function): %d' % len(straddle))
    print('%d files in %d groups' % (total, len(gs)))
    if not write:
        return 0
    extra = []
    if '--also' in sys.argv:
        extra = [l.strip() for l in io.open(sys.argv[sys.argv.index('--also') + 1], encoding='utf-8') if l.strip()]
        compiled += [e for e in extra if e in src]
    io.open(LIST, 'w', encoding='utf-8', newline='\n').write('\n'.join(listed + extra) + '\n')
    how = sys.argv[sys.argv.index('--flip') + 1] if '--flip' in sys.argv else 'finished'
    addrs = set(a for f in compiled for a in src[f])
    if how == 'finished':
        addrs = set(a for a in addrs if st.get(a, (0, ''))[0] >= 100)
    flip(addrs)
    print('build list: %d entries; resolver flags on for %d %s functions' % (len(listed) + len(extra), len(addrs), how))
    return 0


def cmd_snap(path):
    sys.path.insert(0, os.path.join(ROOT, 'tools', 'reimplementation-helper', 'batch'))
    import common
    common.run_reccmp()
    by = common.load_diff()
    out = {}
    for a, e in by.items():
        out['%08x' % a] = [float(e['matching']), common.normalized_ratio(e), e.get('name', '')]
    json.dump(out, io.open(path, 'w', encoding='utf-8'), indent=0)
    print('%d functions in %s; at 100%%: %d, normalized 100%%: %d' % (
        len(out), path, sum(1 for v in out.values() if v[0] >= 1), sum(1 for v in out.values() if v[1] >= 1)))
    return 0


def cmd_table(specs):
    um = unit_map()
    st = status()
    only = units_arg()
    key = 1 if '--by-span' in sys.argv else 0
    snaps = []
    for s in specs:
        label, _, path = s.partition('=')
        snaps.append((label, dict((int(k, 16), v) for k, v in json.load(io.open(path, encoding='utf-8')).items())))
    addrs = sorted(set(a for _, d in snaps for a in d))
    rows = []
    for a in addrs:
        if a not in um or (only and um[a][key] not in only):
            continue
        vals = [d.get(a) for _, d in snaps]
        rows.append((a, um[a], st.get(a, (0.0, ''))[0], vals))
    changed = '--changed' in sys.argv
    print('%-8s %-4s %-4s %6s %s  name' % ('address', 'unit', 'span', 'main', ' '.join('%7s' % l[:7] for l, _ in snaps)))
    lines = []
    for a, (u, sp, name), main, vals in rows:
        nums = [None if v is None else round(v[0] * 100, 1) for v in vals]
        if changed and len(set(n for n in nums if n is not None)) <= 1 and (not nums or nums[0] is None or abs(nums[0] - main) < 0.05 or '--ignore-main' in sys.argv):
            continue
        cells = ' '.join('%7s' % ('-' if n is None else '%.1f' % n) for n in nums)
        print('%08x %-4d %-4d %6.1f %s  %s' % (a, u, sp, main, cells, name))
        lines.append('%08x\t%d\t%d\t%.1f\t%s\t%s' % (a, u, sp, main, '\t'.join('' if n is None else '%.1f' % n for n in nums), name))
    if '--tsv' in sys.argv:
        p = sys.argv[sys.argv.index('--tsv') + 1]
        with io.open(p, 'w', encoding='utf-8', newline='\n') as fh:
            fh.write('address\tunit\tspan\tmain\t%s\tname\n' % '\t'.join(l for l, _ in snaps))
            fh.write('\n'.join(lines) + '\n')
    # summary per snapshot
    for k, (label, d) in enumerate(snaps):
        have = [(a, main, v[k]) for a, _, main, v in rows if v[k] is not None]
        n100 = sum(1 for a, m, v in have if v[0] >= 1)
        nn100 = sum(1 for a, m, v in have if v[1] >= 1)
        print('%-10s %4d functions measured, %4d at 100%%, %4d normalized 100%%, mean %.2f%%' % (
            label, len(have), n100, nn100, 100.0 * sum(v[0] for _, _, v in have) / max(1, len(have))))
    if len(snaps) >= 2:
        for k in range(1, len(snaps)):
            up = dn = 0
            for a, _, main, v in rows:
                if v[0] is None or v[k] is None:
                    continue
                d = v[k][0] - v[0][0]
                if d > 0.0005:
                    up += 1
                elif d < -0.0005:
                    dn += 1
            print('%s against %s: %d higher, %d lower' % (snaps[k][0], snaps[0][0], up, dn))
    return 0


def main(argv):
    if len(argv) >= 2 and argv[0] in ('plan', 'apply'):
        return cmd_plan(argv[1], argv[0] == 'apply')
    if len(argv) >= 2 and argv[0] == 'snap':
        return cmd_snap(argv[1])
    if len(argv) >= 2 and argv[0] == 'table':
        return cmd_table([a for a in argv[1:] if '=' in a and not a.startswith('--')])
    print(__doc__)
    return 2


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
