#!/usr/bin/env python
"""Classify every function below 100% by the blocker its status remark names.

    python tools/compiler-internals/blocker_classes.py [--refs origin/main,fork/improve-r2/*] [--out DIR] [-v]

For every address with a function resolver the newest state is the highest percentage among the status files
of the given refs (default: origin/main and every fork/improve-r2/* branch; read with `git show REF:status/...`).
Each function below 100% gets one class from its remark - the first rule that matches, in the order of RULES,
which puts the specific mechanisms before the catch-alls. Sizes are the byte lengths of the original functions
(unit_image.py). Writes blockers.tsv (one row per function) and prints the table of classes.

The classifier reads remarks; it does not re-measure. A remark that names two mechanisms is counted once, under
the first rule it matches, and `-v` prints the remark beside the class so the assignment can be checked.
"""
import collections
import fnmatch
import io
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unit_image as ui                                                                        # noqa: E402

ROOT = ui.ROOT
STATUS = 'status/addresses-SHC-3BB0A8C1.txt'


# Read by hand from the remarks of the refs above (2026-12-08): the class of the blocker that is LEFT, which is
# not always the first mechanism a remark mentions. A trailing `+` marks a function that additionally needs sight
# of a callee (visibility units or /GL) to reach the percentage recorded. The keyword RULES below only classify
# addresses that are not listed here (new status lines).
HAND = '''
VIS  0047d5b0 00487a30 0054c710 0054d8f0 0054f860 00551980 00553ae0 00554500 00555880 005565d0 00557230 00557f70
VIS  00558cb0 005598d0 00564250 00571c00 00525790 00525870 00525970
ICF  004494e0 0052b860
SYM  0042c620 0044b840 00480980 004a9200 00525ba0
DRAFT 004348d0 00441270 004451c0 0045fdc0+ 00462340 00498fd0 004ae0f0 004b2ae0 004c31a0 004e2050 004e8cf0 0051e300+
DRAFT 00527c80 00531920 0053d030 0054b0d0 00579300
TAIL 00405680 00407190 004140b0 00420d20 004476b0 004706e0 0047bf20 00491040 00497280 00499fa0 0049b5b0 0049db30
TAIL 004a1230 004a4470 004a5320 004bfe20 004d76a0 004e0a50+ 004e66f0+ 004f4290 00516b80 005244d0 00524ca0 00527440
TAIL 00532700
SLOT 00477ee0 00479540+ 0049ddc0 004c62c0 004d6f60 004dfb90 005037b0+ 00523a30 0052cab0
ROT  0041e650 0042c1e0 0043a9f0 00440e50 0044bce0 0045b4a0 00467040 00480210 00491840 00497080 00497180 004a83b0
ROT  004ad920 004b7c90 004bde40 004bffa0 004dd350 004e5ed0 004f3150 0051d7f0 00552f80 00560700+
CSR  00404ae0 00411540 00412730 00414b60 00415110 0041f7c0 0041fc90 00420120 004205b0 00421d70 004306d0 0043c1e0
CSR  00447fa0 00448e90 00454080 00456fd0 00458280 0045ef90 00461570+ 00470040 00472ef0 0047fd50 0048c7b0 004968a0
CSR  00496f90 00497740 00497b80 004999c0 004a8860 004a97d0 004af860 004b0390 004b5f70 004c68d0 004cd2a0 004d1d60
CSR  004d3320 004d3ae0 004de300 004e3980 004e7810 004ef0d0 004f0060 004fa000 00504a30 005162d0 00518380 0051f5c0
CSR  0051fb90 00524930 00524ef0 005263a0 00526f00+ 00527330 0052ba10 00534240 005371f0 00539df0 00542d10 00544750
CSR  0054a7b0 0056c560
SCHED 004084a0 0041b2b0+ 0043c840 0043e6c0 00443a30 00455e10 0045f5b0 004630d0 004692e0 00490060 0049af50 004a6010
SCHED 004aef70 004b66c0 004b9c00 004cc990 004cdcf0 004d2000 004dcc90 004ed0b0 004eee10 004f15c0 004fb4d0 00508030
SCHED 00515da0 00518180 00519990 00521500 00521eb0 005270f0 0052a640 0052a7d0 0052e120+
STRUCT 00402c50 00402e20 0047d6a0 004940b0 004950b0 00499dc0 0049be60 004a79a0 004c13f0 004d5810 004e8430 00504f10+
NONE 00502680+ 004c1770
'''
KEYS = {'VIS': 'unit / callee visibility', 'ICF': 'identical-arm / ICF', 'SYM': 'TU symbol count',
        'DRAFT': 'draft / structural rewrite needed', 'TAIL': 'tail merge / block layout',
        'SLOT': 'stack slot order', 'ROT': 'scratch-register rotation (eax/ecx/edx)',
        'CSR': 'which value gets a callee-saved register', 'SCHED': 'instruction scheduling / operand order',
        'STRUCT': 'real structural difference', 'NONE': 'no remark'}


def hand_table():
    out, also = {}, set()
    for line in HAND.splitlines():
        parts = line.split()
        if not parts:
            continue
        for x in parts[1:]:
            a = int(x.rstrip('+'), 16)
            out[a] = KEYS[parts[0]]
            if x.endswith('+'):
                also.add(a)
    return out, also

# (class, regex on the lower-cased remark). First match wins.
RULES = [
    ('pending',
     r'^pending$'),
    ('identical-arm / ICF',
     r'opt:icf|linker fold|second symbol for|two identical .* arms|folded \(|calls 0x0043a8d0 from two arms'),
    ('unit / callee visibility',
     r'visibility_units|same translation unit|same unit|compiled in the same|/gl list entry|needs its two /gl|'
     r'tu_merge|because it knew the callee|keeps ecx across|reuses ecx|requires used function active|'
     r'needs the /gl|knew the callee'),
    ('TU symbol count',
     r'symbol count|shift_sweep|declaration count|header sync'),
    ('draft / structural rewrite needed',
     r'^draft|heavy structural|needs a structural|instruction mix differs by (\d{3}|[3-9]\d)|\d+ instructions longer|'
     r'\d{3,} instructions against|not register allocation only \(round|decompiler style|plain loops|no gotos|'
     r'severe register|style pass'),
    ('tail merge / block layout',
     r'tail.?merge|fgdocommontailmerge|block layout|laid out|lays out|layout:|epilogue|return block|latch|'
     r'fgcodemotion|fgdfo|arm order|arms of the|one switch arm|shared .* block|kept inline|inline \(jne|'
     r'jumps? back|merged (into|where)|two copies|copy of the|outlines|cross.?jump|branch sense|entry jumps'),
    ('stack slot order',
     r'stack slot|slots? (of|are|exchanged|swapped)|colorstackelements|qsortcolors|frame 0x|frame \d|frame and|'
     r'stack layout|addstackelement|stack element|parameter (slot|home)|in a stack slot|spills? '),
    ('scratch-register rotation (eax/ecx/edx)',
     r'regassign|round.?robin|rotation|rotate|eax/ecx/edx|eax/edx|ecx/edx|eax and ecx|eax/ecx|trade eax|'
     r'takes? eax|takes? edx|takes? ecx|into eax|in ecx instead|edx instead of eax|other two registers|'
     r'swap ecx and edx|temporar(y|ies)'),
    ('which value gets a callee-saved register',
     r'choosephysreg|orderglobregs|insertinlist|globalregalloc|two-cycle|ebx|ebp|edi|esi|callee-saved|'
     r'constant .* register|zero register|keeps? (0|1|zero|5|-1) in|which constant|which value|'
     r'register allocation differs|register choice|register use|colouring key|key \d'),
    ('instruction scheduling / operand order',
     r'schedul|schselectinstrs|base/index|base and index|operand order|operands (as|the other)|order of the|'
     r'reassociat|loaded (after|before|into)|load order|order in which|movsx|movzx|one instruction|one lea|'
     r'one push|x87|anchor|strength-reduc|induction|hoisted|sinks|forwards|peephole|instruction selection|'
     r'sign-extend|loads? '),
    ('real structural difference',
     r'instruction mix differs|mix delta [1-9]|delta [1-9]|instructions (more|fewer|longer)|not register allocation only|'
     r'not register naming only|asm differs|differs'),
]


def refs(spec):
    out = []
    listed = subprocess.run(['git', 'branch', '-r', '--format=%(refname:short)'], cwd=ROOT, capture_output=True,
                            text=True).stdout.split()
    for s in spec.split(','):
        hits = [r for r in listed if fnmatch.fnmatch(r, s)]
        out += hits or [s]
    return out


def read_status(ref):
    r = subprocess.run(['git', 'show', '%s:%s' % (ref, STATUS)], cwd=ROOT, capture_output=True)
    out = {}
    for line in r.stdout.decode('utf-8', 'replace').splitlines():
        m = re.match(r'SHC_3BB0A8C1_0x([0-9A-Fa-f]+)\s*\|\s*([\d.]+)%\s*\|\s*(.*)', line)
        if m:
            out[int(m.group(1), 16)] = (float(m.group(2)), m.group(3).strip())
    return out


def classify(remark):
    r = remark.lower()
    for name, pat in RULES:
        if re.search(pat, r):
            return name
    return 'no remark' if not r or r in ('reimplemented', 'asm differs') else 'other'


def main(argv):
    spec = argv[argv.index('--refs') + 1] if '--refs' in argv else 'origin/main,fork/improve-r2/*'
    out = argv[argv.index('--out') + 1] if '--out' in argv else ui.OUT
    os.makedirs(out, exist_ok=True)
    funcs = ui.load()
    res = ui.resolvers()
    best = {}
    used = refs(spec)
    for ref in used:
        for a, (pct, rem) in read_status(ref).items():
            if a not in res:
                continue
            cur = best.get(a)
            if cur is None or pct > cur[0] or (pct == cur[0] and ref != 'origin/main' and len(rem) > len(cur[1])):
                best[a] = (pct, rem, ref)
    below = sorted(a for a in best if best[a][0] < 100)
    hand, also = hand_table()
    rows = []
    auto = 0
    for a in below:
        pct, rem, ref = best[a]
        f = funcs.get(a)
        cls = hand.get(a)
        if cls is None or rem.lower() == 'pending':
            cls = classify(rem)
            auto += rem.lower() != 'pending'
        rows.append((a, res[a][1], pct, (f.end - f.a) if f else 0, cls, ref, ('[also needs callee visibility] ' if a in also else '') + rem))
    with io.open(os.path.join(out, 'blockers.tsv'), 'w', encoding='utf-8', newline='\n') as fh:
        fh.write('address\tname\tpercent\tbytes\tclass\tref\tremark\n')
        for r in rows:
            fh.write('%08x\t%s\t%.1f\t%d\t%s\t%s\t%s\n' % r)
    print('refs: %s' % ', '.join(used))
    print('%d functions with a resolver, %d at 100%%, %d below (%d classified by hand, %d by keyword rule)' % (
        len(best), len(best) - len(below), len(below), sum(1 for r in rows if r[4] != 'pending') - auto, auto))
    print('%d of the classified functions also need callee visibility for the percentage recorded' % sum(
        1 for r in rows if r[6].startswith('[also')))
    by = collections.defaultdict(list)
    for r in rows:
        by[r[4]].append(r)
    print()
    print('%-44s %5s %8s %7s %s' % ('class', 'count', 'bytes', 'mean %', 'bytes still differing (size x (1 - match))'))
    order = [n for n, _ in RULES] + ['no remark', 'other']
    tb = td = 0
    for n in order:
        g = by.get(n, [])
        if not g:
            continue
        b = sum(x[3] for x in g)
        d = sum(x[3] * (1 - x[2] / 100.0) for x in g)
        tb += b
        td += d
        print('%-44s %5d %8d %7.1f %8.0f' % (n, len(g), b, sum(x[2] for x in g) / len(g), d))
    print('%-44s %5d %8d %7s %8.0f' % ('total', len(rows), tb, '', td))
    if '-v' in argv:
        for n in order:
            for r in by.get(n, []):
                print('%-28s %08x %5.1f %5d %-40s %s' % (n[:28], r[0], r[2], r[3], r[1][:40], r[6][:150]))
    print('wrote %s' % os.path.join(out, 'blockers.tsv'))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
