#!/usr/bin/env python
"""Print the cached disassembly of one function of the original image (name or address), optionally a window.

    python tools/compiler-internals/unit_dis.py NAME|ADDR [FROM TO]
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unit_image as ui                                                                        # noqa: E402


def main(argv):
    funcs = ui.load()
    key = argv[0]
    f = None
    try:
        f = funcs.get(int(key, 16))
    except ValueError:
        pass
    if f is None:
        for g in funcs.values():
            if g.name == key:
                f = g
    if f is None:
        sys.exit('unknown function ' + key)
    lo = int(argv[1], 16) if len(argv) > 1 else 0
    hi = int(argv[2], 16) if len(argv) > 2 else 0xffffffff
    print('%08x-%08x %s::%s  writes %s' % (f.a, f.end, f.cls, f.name, ui.regmask_names(f.wdirect & ui.VOL)))
    for i in f.insns:
        if lo <= i.a <= hi:
            t = ''
            if i.kind in ('call', 'jmp') and i.tgt in funcs:
                t = '   ; ' + funcs[i.tgt].name
            print('  %08x  %-7s %s%s' % (i.a, i.m, i.o, t))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
