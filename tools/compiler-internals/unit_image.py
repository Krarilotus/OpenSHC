#!/usr/bin/env python
"""Disassemble every function of the original image once and cache what the unit-map tools need.

    python tools/compiler-internals/unit_image.py [--rebuild] [--stats]

This is the shared database behind `unit_evidence.py`, `unit_map.py`, `icf_probe.py` and `flags_probe.py`
(see `blocker-proof.md`). It reads `_original/Stronghold Crusader.exe` with capstone only - no Ghidra, no build -
and writes a pickle to `build-RelWithDebInfo/batch/unitmap/image.pickle` (override the folder with UNITMAP_OUT).

What it recovers
  * function starts: every `*.func.hpp` resolver address, every direct call target, every tail-jump target that
    starts on a 16-byte boundary behind `int3` padding, every pointer in .rdata/.data to such a start, and every
    padded 16-byte-aligned block left over in a gap (unreferenced functions);
  * per function: its instructions (recursive descent, switch tables followed), its direct calls and tail jumps,
    which of eax/ecx/edx it writes itself, which of them it reads before writing them (i.e. takes as an argument),
    and every absolute .rdata/.data address it references.

Registers are tracked as 32-bit families (al/ah/ax/eax -> eax). `xor r, r`, `sub r, r` and `sbb r, r` do not count
as reads. A `push r` is recorded apart from other reads, because MSVC also uses `push ecx` as a 4-byte stack
allocation, where the value read is garbage.
"""
import glob
import io
import os
import pickle
import re
import struct
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
EXE = os.path.join(ROOT, '_original', 'Stronghold Crusader.exe')
OUT = os.environ.get('UNITMAP_OUT') or os.path.join(ROOT, 'build-RelWithDebInfo', 'batch', 'unitmap')
RES = re.compile(r'MACRO_FUNCTION_RESOLVER(?:_EXT)?\(\s*([^,]+(?:\([^)]*\))?[^,]*),\s*(true|false),\s*'
                 r'Address::SHC_3BB0A8C1_(0x[0-9A-Fa-f]+),\s*&?([\w:]+)', re.S)

EAX, ECX, EDX, EBX, ESP, EBP, ESI, EDI = range(8)
REGNAMES = ['eax', 'ecx', 'edx', 'ebx', 'esp', 'ebp', 'esi', 'edi']
VOL = (1 << EAX) | (1 << ECX) | (1 << EDX)
FAMILY = {}
for _i, _names in enumerate((('eax', 'ax', 'al', 'ah'), ('ecx', 'cx', 'cl', 'ch'), ('edx', 'dx', 'dl', 'dh'),
                             ('ebx', 'bx', 'bl', 'bh'), ('esp', 'sp'), ('ebp', 'bp'), ('esi', 'si'), ('edi', 'di'))):
    for _n in _names:
        FAMILY[_n] = _i


def regmask_names(mask):
    return ','.join(REGNAMES[i] for i in range(8) if mask >> i & 1) or '-'


class Image(object):
    """The PE: sections, bytes, address <-> file offset."""

    def __init__(self, path=EXE):
        self.d = open(path, 'rb').read()
        d = self.d
        pe = struct.unpack_from('<I', d, 0x3c)[0]
        nsec = struct.unpack_from('<H', d, pe + 6)[0]
        optsz = struct.unpack_from('<H', d, pe + 20)[0]
        self.base = struct.unpack_from('<I', d, pe + 24 + 28)[0]
        self.entry = self.base + struct.unpack_from('<I', d, pe + 24 + 16)[0]
        self.iat = tuple(struct.unpack_from('<II', d, pe + 24 + 96 + 12 * 8))
        self.sections = {}
        for i in range(nsec):
            s = pe + 24 + optsz + 40 * i
            name = d[s:s + 8].rstrip(b'\0').decode()
            vs, va, rs, ro = struct.unpack_from('<IIII', d, s + 8)
            self.sections[name] = (self.base + va, vs, rs, ro)
        self.text = self.sections['.text']
        self.text_lo, self.text_hi = self.text[0], self.text[0] + self.text[1]
        self.rdata_lo, self.rdata_hi = self.sections['.rdata'][0], self.sections['.rdata'][0] + self.sections['.rdata'][1]
        self.data_lo, self.data_hi = self.sections['.data'][0], self.sections['.data'][0] + self.sections['.data'][1]
        self.data_init_hi = self.sections['.data'][0] + self.sections['.data'][2]
        self.iat_lo, self.iat_hi = self.base + self.iat[0], self.base + self.iat[0] + self.iat[1]

    def off(self, va):
        for a, vs, rs, ro in self.sections.values():
            if a <= va < a + rs:
                return va - a + ro
        return None

    def in_text(self, va):
        return self.text_lo <= va < self.text_hi

    def u8(self, va):
        return self.d[self.off(va)]

    def u32(self, va):
        o = self.off(va)
        return struct.unpack_from('<I', self.d, o)[0] if o is not None else None

    def bytes(self, va, n):
        o = self.off(va)
        return self.d[o:o + n]


def resolvers():
    """{addr: (Class, name)} from every *.func.hpp."""
    out = {}
    for p in glob.glob(os.path.join(ROOT, 'src', 'OpenSHC', '**', '*.func.hpp'), recursive=True):
        s = io.open(p, encoding='utf-8', errors='replace').read()
        for m in RES.finditer(s):
            cls, _, name = m.group(4).rpartition('::')
            out[int(m.group(3), 16)] = (cls or '-', name)
    return out


class Insn(object):
    __slots__ = ('a', 'n', 'm', 'o', 'rd', 'wr', 'push', 'kind', 'tgt', 'refs', 'dummy')

    def __repr__(self):
        return '%08x %s %s' % (self.a, self.m, self.o)


class Func(object):
    __slots__ = ('a', 'end', 'insns', 'calls', 'tails', 'indirect', 'imports', 'refs', 'wdirect', 'uses',
                 'tables', 'name', 'cls', 'known', 'src')

    def __repr__(self):
        return '<%08x %s>' % (self.a, self.name)


class Builder(object):
    def __init__(self):
        import capstone
        self.cs = capstone
        self.img = Image()
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.md.detail = True
        self.res = resolvers()
        self.cache = {}

    def decode(self, va):
        """One instruction at va as an Insn, or None."""
        ins = self.cache.get(va)
        if ins is not None:
            return ins
        img = self.img
        if not img.in_text(va):
            return None
        code = img.bytes(va, 16)
        got = list(self.md.disasm(code, va, 1))
        if not got:
            return None
        c = got[0]
        cs = self.cs
        ins = Insn()
        ins.a, ins.n, ins.m, ins.o = c.address, c.size, c.mnemonic, c.op_str
        rd = wr = 0
        try:
            r, w = c.regs_access()
        except Exception:
            r, w = (), ()
        for x in r:
            f = FAMILY.get(c.reg_name(x))
            if f is not None:
                rd |= 1 << f
        for x in w:
            f = FAMILY.get(c.reg_name(x))
            if f is not None:
                wr |= 1 << f
        m = c.mnemonic
        ops = c.operands
        ins.push = 0
        ins.dummy = False
        if m in ('xor', 'sub', 'sbb') and len(ops) == 2 and ops[0].type == cs.x86.X86_OP_REG and \
                ops[1].type == cs.x86.X86_OP_REG and ops[0].reg == ops[1].reg:
            f = FAMILY.get(c.reg_name(ops[0].reg))
            if f is not None:
                rd &= ~(1 << f)
        if m in ('or', 'and') and len(ops) == 2 and ops[0].type == cs.x86.X86_OP_REG and                 ops[1].type == cs.x86.X86_OP_IMM and (ops[1].imm & 0xffffffff) == (0xffffffff if m == 'or' else 0)                 and ops[0].size == 4:
            f = FAMILY.get(c.reg_name(ops[0].reg))          # `or r, -1` / `and r, 0` set a constant
            if f is not None:
                rd &= ~(1 << f)
        if m == 'nop' or (m == 'lea' and ops[1].mem.index == 0 and ops[1].mem.disp == 0 and
                          ops[0].reg == ops[1].mem.base) or                 (m == 'mov' and len(ops) == 2 and ops[0].type == cs.x86.X86_OP_REG and
                 ops[1].type == cs.x86.X86_OP_REG and ops[0].reg == ops[1].reg):
            rd = wr = 0                                     # alignment padding
        if m == 'push' and len(ops) == 1 and ops[0].type == cs.x86.X86_OP_REG:
            f = FAMILY.get(c.reg_name(ops[0].reg))
            if f is not None:
                ins.push = 1 << f
                rd &= ~(1 << f)
        ins.rd, ins.wr = rd & 0xff & ~(1 << ESP), wr & 0xff & ~(1 << ESP)
        ins.kind, ins.tgt = '', None
        if m == 'call':
            ins.wr = 0
            if ops[0].type == cs.x86.X86_OP_IMM:
                ins.kind, ins.tgt = 'call', ops[0].imm & 0xffffffff
            elif ops[0].type == cs.x86.X86_OP_MEM and ops[0].mem.base == 0 and ops[0].mem.index == 0 and \
                    img.iat_lo <= (ops[0].mem.disp & 0xffffffff) < img.iat_hi:
                ins.kind, ins.tgt = 'icall', ops[0].mem.disp & 0xffffffff     # import
            else:
                ins.kind = 'xcall'                                              # indirect
        elif m == 'jmp':
            if ops[0].type == cs.x86.X86_OP_IMM:
                ins.kind, ins.tgt = 'jmp', ops[0].imm & 0xffffffff
            elif ops[0].type == cs.x86.X86_OP_MEM and ops[0].mem.base == 0 and ops[0].mem.index != 0 and \
                    ops[0].mem.scale == 4 and img.in_text(ops[0].mem.disp & 0xffffffff):
                ins.kind, ins.tgt = 'switch', ops[0].mem.disp & 0xffffffff
            elif ops[0].type == cs.x86.X86_OP_MEM and ops[0].mem.base == 0 and ops[0].mem.index == 0 and \
                    img.iat_lo <= (ops[0].mem.disp & 0xffffffff) < img.iat_hi:
                ins.kind, ins.tgt = 'ijmp', ops[0].mem.disp & 0xffffffff
            else:
                ins.kind = 'xjmp'
        elif m in ('ret', 'retn', 'retf', 'iretd'):
            ins.kind = 'ret'
        elif m == 'int3':
            ins.kind = 'int3'
        elif cs.x86.X86_GRP_JUMP in c.groups and ops and ops[0].type == cs.x86.X86_OP_IMM:
            ins.kind, ins.tgt = 'jcc', ops[0].imm & 0xffffffff
        refs = []
        if ins.kind not in ('icall', 'ijmp'):
            for op in ops:
                v = None
                if op.type == cs.x86.X86_OP_MEM and op.mem.disp:
                    v = op.mem.disp & 0xffffffff
                    how = 'm' if (op.mem.base == 0 and op.mem.index == 0) else 'x'
                elif op.type == cs.x86.X86_OP_IMM and ins.kind == '':
                    v = op.imm & 0xffffffff
                    how = 'i'
                if v is not None and (img.rdata_lo <= v < img.data_hi or (img.in_text(v) and how != 'i')):
                    refs.append((v, how))
                elif v is not None and how == 'i' and img.in_text(v):
                    refs.append((v, 'f'))                                       # address of code taken
        ins.refs = refs
        self.cache[va] = ins
        return ins

    # ------------------------------------------------------------------ discovery
    def is_padded_start(self, va):
        """16-byte aligned and behind int3 padding (or the very start of .text)."""
        img = self.img
        if va % 16 or not img.in_text(va):
            return False
        return va == img.text_lo or img.u8(va - 1) == 0xcc

    def explore(self, entry, limit, starts):
        """Recursive descent from entry, staying inside [entry, limit). Returns (insns, tables, new_starts).

        A jump table has no length field; it ends where the next table of the function starts, so the walk is
        repeated with every table start known until no table runs into another one."""
        stops = set()
        while True:
            seen, tables, new = self._explore(entry, limit, starts, stops)
            tstarts = set(t for t, _ in tables)
            if tstarts <= stops or not any(any(t < u < t + n for u in tstarts) for t, n in tables):
                return seen, tables, new
            stops = tstarts

    def _explore(self, entry, limit, starts, stops):
        img = self.img
        seen = {}
        tables = []
        new = set()
        work = [entry]
        table_starts = set()
        while work:
            va = work.pop()
            while va not in seen and entry <= va < limit:
                ins = self.decode(va)
                if ins is None:
                    break
                seen[va] = ins
                k = ins.kind
                if k == 'call':
                    if img.in_text(ins.tgt):
                        new.add(ins.tgt)
                elif k == 'jcc':
                    if entry <= ins.tgt < limit and not (ins.tgt in starts and ins.tgt != entry):
                        work.append(ins.tgt)
                    elif img.in_text(ins.tgt):
                        new.add(ins.tgt)
                elif k == 'jmp':
                    t = ins.tgt
                    inside = entry <= t < limit and t not in starts
                    if inside and t > va and self.is_padded_start(t) and t not in seen:
                        # a forward jump to a padded 16-aligned address: a tail call to the next function,
                        # unless we already walk code beyond it
                        if not any(a > t for a in seen):
                            inside = False
                    if inside:
                        work.append(t)
                    elif img.in_text(t):
                        new.add(t)
                    break
                elif k == 'switch':
                    t = ins.tgt
                    table_starts.add(t)
                    n = 0
                    while True:
                        e = img.u32(t + 4 * n)
                        if e is None or not (entry <= e < limit) or (n and (t + 4 * n) in table_starts) or                                 (n and (t + 4 * n) in stops):
                            break
                        if (t + 4 * n) in seen:
                            break
                        work.append(e)
                        n += 1
                    tables.append((t, 4 * n))
                    break
                elif k in ('ret', 'xjmp', 'ijmp', 'int3'):
                    break
                va += ins.n
        return seen, tables, new

    def build(self):
        img = self.img
        starts = set(a for a in self.res if img.in_text(a))
        starts.add(img.entry)
        src = dict((a, 'resolver') for a in starts)
        # pointers from data to padded starts
        for name in ('.rdata', '.data'):
            a, vs, rs, ro = img.sections[name]
            blob = img.d[ro:ro + rs]
            for i in range(0, len(blob) - 3, 4):
                v = struct.unpack_from('<I', blob, i)[0]
                if img.text_lo <= v < img.text_hi and v not in starts and self.is_padded_start(v):
                    starts.add(v)
                    src[v] = 'dataptr'
        funcs = {}
        rounds = 0
        while True:
            rounds += 1
            order = sorted(starts)
            nxt = dict(zip(order, order[1:] + [img.text_hi]))
            added = set()
            for a in order:
                if a in funcs and funcs[a][3] == nxt[a]:
                    continue
                seen, tables, new = self.explore(a, nxt[a], starts)
                funcs[a] = (seen, tables, new, nxt[a])
                for t in new:
                    if t not in starts:
                        added.add(t)
                        src.setdefault(t, 'target')
            if not added:
                # gaps: padded aligned code that nothing references
                covered = []
                for a in order:
                    seen, tables, _, _ = funcs[a]
                    end = max([i.a + i.n for i in seen.values()] + [t + n for t, n in tables] + [a + 1])
                    covered.append((a, end))
                for (a, end), b in zip(covered, order[1:] + [img.text_hi]):
                    p = end
                    while p < b:
                        if img.u8(p) in (0xcc, 0x90) or p % 16:
                            p += 1
                            continue
                        if self.is_padded_start(p) and p not in starts:
                            ins = self.decode(p)
                            if ins is not None and ins.kind != 'int3':
                                added.add(p)
                                src[p] = 'gap'
                        break
            if not added or rounds > 40:
                break
            starts |= added
        out = {}
        for a in sorted(starts):
            seen, tables, new, _ = funcs[a]
            if not seen:
                continue
            f = Func()
            f.a = a
            f.insns = [seen[k] for k in sorted(seen)]
            f.tables = tables
            f.end = max([i.a + i.n for i in f.insns] + [t + n for t, n in tables])
            f.calls = [(i.a, i.tgt) for i in f.insns if i.kind == 'call']
            f.tails = [(i.a, i.tgt) for i in f.insns if i.kind in ('jmp', 'jcc') and i.tgt in starts and i.tgt != a
                       and not (a <= i.tgt < f.end and i.tgt in seen)]
            f.indirect = sum(1 for i in f.insns if i.kind in ('xcall', 'xjmp'))
            f.imports = sum(1 for i in f.insns if i.kind in ('icall', 'ijmp'))
            f.refs = [(i.a, v, how) for i in f.insns for v, how in i.refs]
            f.wdirect = 0
            for i in f.insns:
                f.wdirect |= i.wr
            f.cls, f.name = self.res.get(a, ('?', 'FUN_%08x' % a))
            f.known = a in self.res
            f.src = src.get(a, '?')
            f.uses = 0
            out[a] = f
        self.mark_dummy_pushes(out)
        return out

    def mark_dummy_pushes(self, funcs):
        """`push ecx` whose slot is written before it is read is a stack allocation, not a use of ecx:
        directly at function entry (frame of 4/8 bytes) or as the slot of an `fstp [esp]` argument."""
        for f in funcs.values():
            ins = f.insns
            for k, i in enumerate(ins):
                if not i.push:
                    continue
                nx = ins[k + 1] if k + 1 < len(ins) else None
                if nx is not None and nx.m in ('fstp', 'fst', 'fistp', 'fist') and '[esp]' in nx.o:
                    i.dummy = True
            # entry allocation: leading run of `push ecx` in a function that later addresses esp slots
            k = 0
            while k < len(ins) and ins[k].m == 'push' and ins[k].push == (1 << ECX):
                ins[k].dummy = None        # undecided: could be a save or an allocation
                k += 1


def load(rebuild=False):
    """{'funcs': {addr: Func}, 'image': Image-less dict of ranges}; built on first use."""
    os.makedirs(OUT, exist_ok=True)
    p = os.path.join(OUT, 'image.pickle')
    if os.path.exists(p) and not rebuild and os.path.getmtime(p) > os.path.getmtime(os.path.abspath(__file__)):
        with open(p, 'rb') as fh:
            return pickle.load(fh)
    b = Builder()
    funcs = b.build()
    with open(p, 'wb') as fh:
        pickle.dump(funcs, fh, protocol=pickle.HIGHEST_PROTOCOL)
    return funcs


def main(argv):
    funcs = load('--rebuild' in argv)
    img = Image()
    known = [f for f in funcs.values() if f.known]
    print('%d functions, %d with a resolver name; text %08x-%08x' % (len(funcs), len(known), img.text_lo, img.text_hi))
    by = {}
    for f in funcs.values():
        by[f.src] = by.get(f.src, 0) + 1
    print('found through: ' + ', '.join('%s %d' % kv for kv in sorted(by.items())))
    code = sum(f.end - f.a for f in funcs.values())
    print('bytes inside functions: %d of %d (%.1f%%)' % (code, img.text_hi - img.text_lo, 100.0 * code / (img.text_hi - img.text_lo)))
    print('instructions: %d' % sum(len(f.insns) for f in funcs.values()))
    order = sorted(funcs)
    bad = [(a, b) for a, b in zip(order, order[1:]) if funcs[a].end > b]
    print('functions overlapping the next start: %d %s' % (len(bad), ' '.join('%08x' % a for a, _ in bad[:8])))
    if '--stats' in argv:
        gaps = 0
        for a, b in zip(order, order[1:]):
            g = img.bytes(funcs[a].end, b - funcs[a].end)
            if g.strip(b'\xcc\x90'):
                gaps += 1
                if gaps <= 15:
                    print('  unexplained bytes %08x-%08x (%d) after %s' % (funcs[a].end, b, len(g), funcs[a].name))
        print('gaps with non-padding bytes: %d' % gaps)
    return 0


if __name__ == '__main__':
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import unit_image          # so the pickled classes belong to the module, not to __main__
    sys.exit(unit_image.main(sys.argv[1:]))
