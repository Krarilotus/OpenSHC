"""Find inlined copies of small functions in the original image.

A member function that reads fields of a global object addresses them as [ecx + offset] in its out-of-line body and
as [ABSOLUTE] once it is inlined into a caller that names the global. So an inlined copy shows up as the body's
field accesses with the object's address folded in, next to the body's constants.

usage (from the repository root; needs capstone, e.g. the reccmp venv's python):
       inline_scan.py show ADDR SIZE                  disassemble one function
       inline_scan.py scan TARGETS.json RESULT.json   count the calls and the inlined copies per design unit
                                                      (targets: inline_probe/inline_targets.json)
"""
import csv
import os
import struct
import sys

import capstone
from capstone import x86_const as X

EXE = os.environ.get('OPENSHC_EXE', '_original/Stronghold Crusader.exe')
MAP = os.environ.get('OPENSHC_UNIT_FUNCTIONS', 'cmake/translation-units-functions.tsv')

data = open(EXE, 'rb').read()
pe = struct.unpack_from('<I', data, 0x3c)[0]
nsec = struct.unpack_from('<H', data, pe + 6)[0]
opt = struct.unpack_from('<H', data, pe + 20)[0]
base = struct.unpack_from('<I', data, pe + 24 + 28)[0]
secs = []
for i in range(nsec):
    o = pe + 24 + opt + 40 * i
    name = data[o:o + 8].rstrip(b'\0').decode()
    vsize, va, rsize, raw = struct.unpack_from('<IIII', data, o + 8)
    secs.append((name, base + va, vsize, raw, rsize))


def read(va, n):
    for name, sva, vsize, raw, rsize in secs:
        if sva <= va < sva + max(vsize, rsize):
            off = raw + (va - sva)
            return data[off:off + n]
    return b''


md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
md.detail = True


def dis(va, size):
    return list(md.disasm(read(va, size), va))


if sys.argv[1] == 'show':
    for ins in dis(int(sys.argv[2], 16), int(sys.argv[3])):
        print('%08X  %-6s %s' % (ins.address, ins.mnemonic, ins.op_str))
    sys.exit()

funcs = []
for r in csv.DictReader(open(MAP, encoding='utf-8'), delimiter='\t'):
    if r['unit'] != 'H':            # header functions are what we look for, not hosts
        funcs.append((int(r['address'], 16), r['name'], r['class'], int(r['size']), int(r['unit'])))


def mem_disps(ins):
    out = []
    for op in ins.operands:
        if op.type == X.X86_OP_MEM and op.mem.disp:
            out.append((op.mem.disp & 0xffffffff, op.mem.base, op.mem.index, op.mem.scale))
    return out


def imms(ins):
    return [op.imm & 0xffffffff for op in ins.operands if op.type == X.X86_OP_IMM]


def calls(ins):
    if ins.mnemonic == 'call' and ins.operands and ins.operands[0].type == X.X86_OP_IMM:
        return ins.operands[0].imm & 0xffffffff
    return None


# pattern parameters are filled in by the caller of scan(): see the __main__ block
def scan(targets):
    """targets: name -> dict(addr=out-of-line address, lo/hi=absolute range of the field it reads,
                             imm=constant that must appear within WINDOW instructions before, or None)"""
    WINDOW = 12
    res = {t: dict(inline=[], call=[]) for t in targets}
    for va, name, cls, size, unit in funcs:
        code = dis(va, size)
        for t, p in targets.items():
            if va == p['addr']:
                continue
            ncall = sum(1 for ins in code if calls(ins) == p['addr'])
            ninl = 0
            last = -99
            for i, ins in enumerate(code):
                hit = any(p['lo'] <= d < p['hi'] and (b == 0 or p.get('anybase')) for d, b, ix, sc in mem_disps(ins))
                if not hit:
                    continue
                if p.get('imm') is not None:
                    near = code[max(0, i - WINDOW):i + 1]
                    if not any(p['imm'] in imms(j) for j in near):
                        continue
                if p.get('second'):
                    lo2, hi2 = p['second']
                    near = code[i:i + WINDOW]
                    if not any(lo2 <= d < hi2 for j in near for d, b, ix, sc in mem_disps(j)):
                        continue
                if i - last > 2:
                    ninl += 1
                last = i
            if ncall:
                res[t]['call'].append((va, name, cls, unit, ncall))
            if ninl:
                res[t]['inline'].append((va, name, cls, unit, ninl))
    return res


if __name__ == '__main__':
    import collections
    import json
    targets = json.load(open(sys.argv[2]))
    for t in targets.values():
        for k in ('addr', 'lo', 'hi', 'imm'):
            if isinstance(t.get(k), str):
                t[k] = int(t[k], 16)
        if t.get('second'):
            t['second'] = [int(x, 16) for x in t['second']]
    res = scan(targets)
    for t, r in res.items():
        cu = collections.Counter(u for _, _, _, u, n in r['call'])
        iu = collections.Counter(u for _, _, _, u, n in r['inline'])
        print('== %s: out-of-line calls from %d functions (%d sites) in units %s' % (
            t, len(r['call']), sum(x[4] for x in r['call']), dict(sorted(cu.items()))))
        print('   inlined copies in %d functions (%d sites) in units %s' % (
            len(r['inline']), sum(x[4] for x in r['inline']), dict(sorted(iu.items()))))
        both = {x[0] for x in r['call']} & {x[0] for x in r['inline']}
        print('   functions with both a call and an inlined copy:', len(both))
        for x in r['inline'][:6]:
            print('      inline in %08X %s (%s, unit %d) x%d' % x)
    json.dump({t: {k: [list(x) for x in v] for k, v in r.items()} for t, r in res.items()},
              open(sys.argv[3], 'w'), indent=0)
