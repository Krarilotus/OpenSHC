#!/usr/bin/env python
"""Check the rule by which cl 14.00 /O2 orders the functions of one translation unit, on random call graphs.

    python tools/compiler-internals/emit_order_probe.py [N=40] [--seed S] [--cycles] [-v]

`CgBottomUpOrder` (c2.dll 0x10b05bd0, called from `CgBuildCallGraph` 0x10b056b0 after `CgIdentifyRecursion`)
sweeps the list of functions, which starts in source order, again and again. In each sweep it emits every
function all of whose callees (edges not flagged as recursion) are already emitted - including callees emitted
earlier in the same sweep - and leaves the rest for the next sweep. So

    the image order of a unit = sweep 1, sweep 2, ...   and inside every sweep: source order.

This script generates N translation units with a random acyclic call graph (or, with --cycles, with a few
back edges added) in a random source order, compiles each with the project's optimisation flags, reads the
PROC order out of the /FA listing and compares it with `simulate()`. It prints the number of exact agreements.
"""
import os
import random
import re
import subprocess
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
TC = os.path.join(ROOT, 'MSVC1400-SP1')
OUT = os.path.join(os.environ.get('UNITMAP_OUT') or os.path.join(ROOT, 'build-RelWithDebInfo', 'batch', 'unitmap'),
                   'emit_order')


def simulate(order, calls, back=()):
    """order: names in source order; calls: {name: set(callees)}; back: edges (a, b) ignored as recursion."""
    left = list(order)
    done = []
    emitted = set()
    while left:
        progress = False
        nxt = []
        for f in left:
            if all(c in emitted or (f, c) in back or c == f for c in calls.get(f, ())):
                emitted.add(f)
                done.append(f)
                progress = True
            else:
                nxt.append(f)
        left = nxt
        if not progress:
            done += ['?'] * len(left)
            break
    return done


def source(order, calls):
    lines = ['extern int g[64];', 'extern "C" int __declspec(noinline) ext(int);']
    for f in order:
        lines.append('int %s(int);' % f)
    for k, f in enumerate(order):
        body = ['int s = x + %d;' % k, 'for (int i = 0; i < 64; i++) s += g[i] * g[63 - i] + ext(s);']
        for c in sorted(calls.get(f, ())):
            body.append('s += %s(s ^ %d);' % (c, k))
        lines.append('int %s(int x) { %s return s; }' % (f, ' '.join(body)))
    return '\n'.join(lines) + '\n'


def compile_order(name, text):
    os.makedirs(OUT, exist_ok=True)
    open(os.path.join(OUT, name + '.cpp'), 'w').write(text)
    env = dict(os.environ)
    env['PATH'] = os.path.join(TC, 'VC', 'bin') + os.pathsep + os.path.join(TC, 'Common7', 'IDE') + os.pathsep + env['PATH']
    env['INCLUDE'] = os.path.join(TC, 'VC', 'include')
    r = subprocess.run([os.path.join(TC, 'VC', 'bin', 'cl.exe'), '/nologo', '/c', '/FA', '/GS-', '/O2', '/Ob0',
                        '/Fo' + name + '.obj', '/Fa' + name + '.asm', name + '.cpp'],
                       cwd=OUT, env=env, capture_output=True, text=True)
    if r.returncode:
        sys.exit(r.stdout[-2000:] + r.stderr[-2000:])
    asm = open(os.path.join(OUT, name + '.asm'), errors='replace').read()
    return [re.match(r'\?(\w+)@@', l).group(1) for l in asm.splitlines() if re.match(r'^\?\w+@@\S+ PROC', l)]


def main(argv):
    n = int(argv[0]) if argv and argv[0].isdigit() else 40
    rng = random.Random(int(argv[argv.index('--seed') + 1]) if '--seed' in argv else 1)
    cycles = '--cycles' in argv
    verbose = '-v' in argv
    ok = 0
    for t in range(n):
        k = rng.randint(5, 14)
        names = ['f%02d' % i for i in range(k)]
        rank = names[:]
        rng.shuffle(rank)                         # rank[i] may call rank[j] for j < i only: acyclic
        calls = {}
        for i, f in enumerate(rank):
            cands = rank[:i]
            calls[f] = set(rng.sample(cands, min(len(cands), rng.randint(0, 3))))
        back = set()
        if cycles:
            for _ in range(rng.randint(1, 2)):
                i = rng.randrange(k)
                j = rng.randrange(i, k)
                calls[rank[i]].add(rank[j])     # an edge up the ranking (or to itself) closes a cycle
        order = names[:]
        rng.shuffle(order)
        got = compile_order('t%03d' % t, source(order, calls))
        want = simulate(order, calls)
        same = got == want
        ok += same
        if verbose or not same:
            print('t%03d %s' % (t, 'ok' if same else 'DIFFERENT'))
            print('   source  ' + ' '.join(order))
            print('   calls   ' + '; '.join('%s>%s' % (f, ','.join(sorted(c))) for f, c in sorted(calls.items()) if c))
            print('   cl      ' + ' '.join(got))
            print('   model   ' + ' '.join(want))
    print('%d of %d translation units emitted exactly as the sweep rule predicts' % (ok, n))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
