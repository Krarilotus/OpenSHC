#!/usr/bin/env python
"""Do the shift-sensitive functions of one translation unit agree on one TU symbol-count offset?

    python tools/compiler-internals/unit_shift.py OUTDIR MEMBER [MEMBER ...] [--shifts 0-63] [-j 3]

MEMBER is a .cpp path in the work tree or REF:PATH (taken with `git show`), given in address order. The tool
sweeps every member twice with shift_sweep.py (N dummy typedefs in front, which moves every later symbol number
by N; msvc-backend.md "The TU symbol count decides some register choices"):

  alone    each member in its own file, as the project builds it today;
  merged   all members concatenated in address order into one file - one translation unit, so a later member
           sees every declaration of the earlier ones and one padding N moves all of them together.

It prints, per function, the shifts at which it reaches its best ratio in each layout, and for the merged layout
the shifts at which *every* member is at its best. If that set is empty, no single per-unit offset reproduces
all members, and the dependence is finer than one number per unit. REF members are written beside their folder
for the run and removed again. Results: OUTDIR/alone.jsonl, OUTDIR/merged.jsonl, OUTDIR/merged.cpp.
"""
import io
import json
import os
import re
import subprocess
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
SWEEP = os.path.join(ROOT, 'tools', 'compiler-internals', 'shift_sweep.py')
MARK = re.compile(r'FUNCTION: STRONGHOLDCRUSADER (0x[0-9A-Fa-f]+)[^\n]*\n[^\n(]*?(?:(\w+)::)?(\w+)\(')


def absolute_includes(s, srcdir):
    def fix(m):
        rel = m.group(1)
        if rel.startswith('.'):
            p = os.path.normpath(os.path.join(srcdir, rel))
            rel = os.path.relpath(p, os.path.join(ROOT, 'src')).replace(os.sep, '/')
        return '#include "%s"' % rel
    return re.sub(r'#include "([^"]+)"', fix, s)


def arg(flag, default):
    return sys.argv[sys.argv.index(flag) + 1] if flag in sys.argv else default


def sweep(out_jsonl, path, name, shifts, jobs):
    subprocess.run([sys.executable, SWEEP, out_jsonl, path, '--name', name, '--shifts', shifts, '-j', jobs],
                   cwd=ROOT, capture_output=True, text=True)


def windows(jsonl):
    by = {}
    if os.path.exists(jsonl):
        for line in io.open(jsonl, encoding='utf-8'):
            r = json.loads(line)
            if 'ratio' in r:
                by.setdefault(r['name'], {})[r['shift']] = r['ratio']
    return by


def spans(xs):
    out, start = [], None
    xs = sorted(xs)
    for i, x in enumerate(xs):
        if start is None:
            start = x
        if i + 1 == len(xs) or xs[i + 1] != x + 1:
            out.append(str(start) if start == x else '%d-%d' % (start, x))
            start = None
    return ','.join(out) or '-'


def main(argv):
    pos = [a for a in argv if not a.startswith('-') and not re.match(r'^\d+(-\d+)?(,\d+(-\d+)?)*$', a)]
    outdir, members = os.path.abspath(pos[0]), pos[1:]
    shifts, jobs = arg('--shifts', '0-63'), arg('-j', '3')
    os.makedirs(outdir, exist_ok=True)
    temps, files = [], []
    try:
        for m in members:
            if ':' in m and not os.path.exists(m) and not re.match(r'^[A-Za-z]:[\\/]', m):
                ref, path = m.split(':', 1)
                text = subprocess.run(['git', 'show', m], cwd=ROOT, capture_output=True, check=True).stdout.decode('utf-8')
                p = os.path.join(ROOT, path)[:-4] + '__unitshift.cpp'
                io.open(p, 'w', encoding='utf-8', newline='\n').write(text)
                temps.append(p)
                files.append(p)
            else:
                files.append(os.path.abspath(os.path.join(ROOT, m)))
        names = []
        merged = ''
        for p in files:
            s = io.open(p, encoding='utf-8').read().replace('\r\n', '\n')
            names += [(p, mm.group(3)) for mm in MARK.finditer(s)]
            merged += absolute_includes(s, os.path.dirname(p)) + '\n'
        # the merged unit sits beside the first member, so shift_sweep's scratch copies land in the source tree
        mpath = files[0][:-4] + '__unitshift_merged.cpp'
        io.open(mpath, 'w', encoding='utf-8', newline='\n').write(merged)
        io.open(os.path.join(outdir, 'merged.cpp'), 'w', encoding='utf-8', newline='\n').write(merged)
        temps.append(mpath)
        alone_j, merged_j = os.path.join(outdir, 'alone.jsonl'), os.path.join(outdir, 'merged.jsonl')
        for p, n in names:
            print('sweeping %s alone and merged' % n, flush=True)
            sweep(alone_j, p, n, shifts, jobs)
            sweep(merged_j, mpath, n, shifts, jobs)
    finally:
        for p in temps:
            if os.path.exists(p):
                os.remove(p)
    alone, merged = windows(alone_j), windows(merged_j)
    common = None
    print()
    print('%-50s %-7s %-28s %-7s %s' % ('function', 'alone', 'best shifts alone', 'merged', 'best shifts merged'))
    for _, n in names:
        a, m = alone.get(n, {}), merged.get(n, {})
        ba = max(a.values()) if a else None
        bm = max(m.values()) if m else None
        ga = [s for s, v in a.items() if v == ba]
        gm = [s for s, v in m.items() if v == bm]
        common = set(gm) if common is None else common & set(gm)
        print('%-50s %-7s %-28s %-7s %s' % (n[:50], '%.4f' % ba if ba is not None else '-', spans(ga)[:28],
                                         '%.4f' % bm if bm is not None else '-', spans(gm)))
        print('%-50s %-7s %-28s %-7s' % ('    at shift 0', '%.4f' % a.get(0, -1), '', '%.4f' % m.get(0, -1)))
    print()
    print('shifts at which every member of the merged unit is at its best: %s' % spans(common or []))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
