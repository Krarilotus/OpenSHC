"""Convert struct-resolver globals to plain variables: one declaration in the Globals header, one definition in the
translation unit cmake/data-visibility.txt assigns it to.

usage:
  python -I tools/reimplementation-control/convert_globals.py [--dry-run] NAME...
  python -I tools/reimplementation-control/convert_globals.py [--dry-run] --owner FUNCTION
         (every global data-visibility.txt lists under FUNCTION)

For each NAME (the name in src/OpenSHC/Globals/NAME.hpp):

1. The header loses MACRO_STRUCT_RESOLVER / MACRO_STRUCT_INSTANCE and gets a plain declaration
       // GLOBAL: STRONGHOLDCRUSADER 0x00B98658
       // OpenSHC::DAT_CurrentPlayerUnitLosses
       namespace OpenSHC {
       extern int DAT_CurrentPlayerUnitLosses;
       }
   The marker's second line is the variable's qualified name, which reccmp looks up in the PDB.
2. Every use in src/ is rewritten: `NAME::instance` -> `NAME`, `NAME::ptr` -> `(&NAME)`. A `NAME::ptr->` is
   rewritten to `NAME_ptr->`, with `extern __declspec(selectany) T* const NAME_ptr = &NAME;` in the header: a
   constant pointer object compiles exactly like the resolver's `ptr` (probe q2c), while `(&NAME)->` and `NAME.`
   change the load order in some expressions.
3. src/symbols/data.asm binds the plain name to the original address instead of StructResolver::Extern<...>
   (the mangled name comes from a probe compile with the bundled cl.exe). That binding is what a build without
   the definition links against - the equivalent of the resolver flag `false`. The build drops the line when it
   compiles the definition (cmake/data-visibility-units.py).

Globals constructed with arguments (StructResolver::ConstructedInstance, Global/Init/*.cpp) are refused for now:
their Init file would have to become the definition (`T NAME(args);`) and its SYNTHETIC markers renamed.
--dry-run prints what would change and writes nothing.
"""
import io
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
GLOBALS = os.path.join(ROOT, 'src', 'OpenSHC', 'Globals')
DATA_ASM = os.path.join(ROOT, 'src', 'symbols', 'data.asm')
MANIFEST = os.path.join(ROOT, 'cmake', 'data-visibility.txt')
RES = re.compile(r'^MACRO_STRUCT_RESOLVER\((.+),\s*(?:true|false),\s*Address::SHC_3BB0A8C1_0x([0-9A-Fa-f]+)\)\s*(\w+);\n',
                 re.M)
INST = re.compile(r'^MACRO_STRUCT_INSTANCE\(Address::SHC_3BB0A8C1_0x[0-9A-Fa-f]+\);\n', re.M)
MARK = re.compile(r'^// GLOBAL: STRONGHOLDCRUSADER (0x[0-9A-Fa-f]+)\n// .*\n', re.M)


def declarator(type_text, name):
    """`int[9][10]`, NAME -> `int NAME[9][10]`; a plain type -> `T NAME`."""
    t = type_text.strip()
    if '(' in t:
        sys.exit('convert_globals: %s: function-pointer type %r needs a typedef; not handled' % (name, t))
    i = t.find('[')
    return '%s %s%s' % (t[:i].rstrip(), name, t[i:]) if i >= 0 else '%s %s' % (t, name)


def owned_by(function):
    names, cur = [], None
    for line in io.open(MANIFEST, encoding='utf-8'):
        text = line.split('#', 1)[0].rstrip()
        if not text.strip():
            continue
        if not line.startswith((' ', '\t')):
            cur = text.strip()
        elif cur == function:
            names.append(text.strip().split()[-1])
    return names


def mangled_names(items):
    """{qualified name: mangled name} from one probe compile that defines every global."""
    tc = os.path.join(ROOT, 'MSVC1400-SP1')
    work = tempfile.mkdtemp()
    # The header itself cannot be included: its resolver typedef has the variable's name. Its includes and `using`
    # lines give the declarator its types.
    src = ['#include "precomp/pch.h"']
    for it in items:
        src.extend(re.findall(r'^#include .*$', it['text'], re.M))
    for it in items:
        usings = ' '.join(re.findall(r'^using [^;]+;$', it['text'], re.M))
        src.append('namespace %s { %s %s; }' % (it['ns'], usings, it['decl']))
    io.open(os.path.join(work, 'mangle.cpp'), 'w').write('\n'.join(src) + '\n')
    env = dict(os.environ)
    env['PATH'] = os.pathsep.join([os.path.join(tc, 'VC', 'bin'), os.path.join(tc, 'Common7', 'IDE'), env['PATH']])
    env['INCLUDE'] = os.pathsep.join(
        [os.path.join(tc, 'VC', 'include'), os.path.join(tc, 'VC', 'PlatformSDK', 'Include'), os.path.join(ROOT, 'src'),
         os.path.join(ROOT, 'src', 'precomp')] +
        [os.path.join(ROOT, 'dependencies', p) for p in ('recreated/include', 'DXSDK_Aug2007/include', 'pklib',
                                                         'ucp3/include', 'lua/include')])
    r = subprocess.run([os.path.join(tc, 'VC', 'bin', 'cl.exe'), '/nologo', '/c', '/EHsc', '/DOPEN_SHC_DLL',
                        '/DREIMPLEMENTED_CRT=0', '/FAs', '/Famangle.asm', '/Fomangle.obj', 'mangle.cpp'],
                       cwd=work, env=env, capture_output=True, text=True)
    if r.returncode:
        sys.exit('convert_globals: the probe compile failed (are the headers already converted?):\n' + r.stdout[-3000:])
    out = {}
    for m in re.finditer(r'^PUBLIC\s+(\S+)\s*;\s*(\S+)', io.open(os.path.join(work, 'mangle.asm'),
                                                                   errors='replace').read(), re.M):
        out[m.group(2)] = m.group(1)
    return out


def main(argv):
    dry = '--dry-run' in argv
    args = [a for a in argv if a != '--dry-run']
    if args[:1] == ['--owner']:
        names = owned_by(args[1])
    else:
        names = args
    if not names:
        sys.exit(__doc__)
    items = []
    for name in names:
        path = os.path.join(GLOBALS, name + '.hpp')
        text = io.open(path, encoding='utf-8').read()
        if 'ConstructedInstance' in text:
            sys.exit('convert_globals: %s is constructed with arguments (Global/Init); not handled yet' % name)
        m = RES.search(text)
        if not m:
            sys.exit('convert_globals: %s has no MACRO_STRUCT_RESOLVER line (already converted?)' % name)
        ns = re.search(r'^namespace (\w+) \{', text, re.M).group(1)
        items.append(dict(name=name, path=path, text=text, m=m, ns=ns, type=m.group(1).strip(),
                          address=int(m.group(2), 16), decl=declarator(m.group(1), name)))

    # uses in the tree
    pattern = re.compile(r'\b(%s)::(instance|ptr)\b(\s*->)?' % '|'.join(re.escape(i['name']) for i in items))
    arrow = set()
    edits = {}
    for d, dirs, files in os.walk(os.path.join(ROOT, 'src')):
        for f in files:
            if not f.endswith(('.cpp', '.hpp', '.h')):
                continue
            p = os.path.join(d, f)
            t = io.open(p, encoding='utf-8', errors='surrogateescape').read()
            if not pattern.search(t):
                continue

            def sub(mm):
                n, member, arr = mm.group(1), mm.group(2), mm.group(3)
                if member == 'instance':
                    return n + (arr or '')
                if arr:
                    arrow.add(n)
                    return n + '_ptr' + arr
                return '(&%s)' % n
            edits[p] = pattern.sub(sub, t)

    asm = io.open(DATA_ASM, encoding='utf-8').read()
    mangled = mangled_names(items) if not dry else {}
    for it in items:
        q = '%s::%s' % (it['ns'], it['name'])
        body = it['text']
        body = INST.sub('', body)
        decl = 'extern %s;\n' % it['decl']
        if it['name'] in arrow:
            tptr = it['type'] + '*' if '[' not in it['type'] else None
            if tptr is None:
                sys.exit('convert_globals: %s::ptr-> on an array type is not handled' % it['name'])
            decl += '// The resolver\'s `ptr`, kept as a constant pointer: it compiles differently from `(&%s)->`.\n' \
                    'extern __declspec(selectany) %s const %s_ptr = &%s;\n' % (it['name'], tptr, it['name'], it['name'])
        body = RES.sub(lambda mm: decl, body, count=1)
        body = MARK.sub(lambda mm: '// GLOBAL: STRONGHOLDCRUSADER %s\n// %s\n' % (mm.group(1), q), body, count=1)
        it['new'] = body
        # data.asm: the Extern binding of this address -> the plain name
        eq = re.search(r'^(\S+) EQU 0*%Xh$' % it['address'], asm, re.M)
        if not eq:
            sys.exit('convert_globals: no EQU for 0x%08X in data.asm' % it['address'])
        old = eq.group(1)
        if not dry:
            new = mangled.get(q)
            if not new:
                sys.exit('convert_globals: the probe compile did not define %s' % q)
            asm = asm.replace('PUBLIC %s\n' % old, 'PUBLIC %s\n' % new, 1)
            asm = asm.replace('%s EQU' % old, '%s EQU' % new, 1)
            it['mangled'] = new
    for it in items:
        print('%-44s %-22s %s%s' % (it['name'], it['type'], it.get('mangled', '(dry run)'),
                                    '  +%s_ptr' % it['name'] if it['name'] in arrow else ''))
    print('%d sources with uses rewritten' % len(edits))
    if dry:
        return 0
    for it in items:
        io.open(it['path'], 'w', encoding='utf-8', newline='\n').write(it['new'])
    for p, t in edits.items():
        io.open(p, 'w', encoding='utf-8', errors='surrogateescape', newline='\n').write(t)
    io.open(DATA_ASM, 'w', encoding='utf-8', newline='\n').write(asm)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
