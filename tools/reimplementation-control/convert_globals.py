"""Convert struct-resolver globals to plain variables: one declaration in the Globals header, one definition in the
translation unit cmake/data-visibility.txt assigns it to.

usage:
  python -I tools/reimplementation-control/convert_globals.py [--dry-run] [--root DIR] --all
  python -I tools/reimplementation-control/convert_globals.py [--dry-run] [--root DIR] NAME...
  python -I tools/reimplementation-control/convert_globals.py [--dry-run] [--root DIR] --asm-only

NAME is the name of src/OpenSHC/Globals/NAME.hpp; --all takes every header that still has a MACRO_STRUCT_RESOLVER.
--root runs on another copy of the tree. For each global:

1. Header: MACRO_STRUCT_RESOLVER / MACRO_STRUCT_INSTANCE and the ConstructedInstance specialization go; it declares
       // GLOBAL: STRONGHOLDCRUSADER 0x00B98658
       // OpenSHC::DAT_CurrentPlayerUnitLosses
       namespace OpenSHC {
       extern int DAT_CurrentPlayerUnitLosses;
       }
   The marker's second line is the variable's qualified name, which reccmp looks up in the PDB.
2. Uses in src/: `NAME::instance` -> `NAME`, `NAME::ptr` -> `(&NAME)`. `NAME::ptr->` -> `NAME_ptr->`, with
   `extern __declspec(selectany) T* const NAME_ptr = &NAME;` in the header: a constant pointer object compiles
   exactly like the resolver's `ptr` (probe q2c), `(&NAME)->` and `NAME.` change the load order.
3. Global/Init: the definition a global is constructed with becomes a plain one -
   `template T StructResolver::Instance<T, A>::instance;` -> `T OpenSHC::NAME;` and
   `template <> T StructResolver::ConstructedInstance<T, A>::instance(args);` -> `T OpenSHC::NAME(args);` - and the
   SYNTHETIC markers name `dynamic initializer for 'OpenSHC::NAME''` (and the atexit destructor alike). The build
   includes such a file in the owner unit's wrapper when it defines the global (cmake/function-visibility-units.py).
4. src/symbols/data.asm: each global's EQU binds its plain mangled name, read from a probe compile of all converted
   headers (EXTRN lines of a /FA listing). That binding is what a build without the definition links against - the
   equivalent of the resolver flag `false`. --asm-only redoes just this step.
--dry-run counts what would change and writes nothing.
"""
import io
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
RES = re.compile(r'^MACRO_STRUCT_RESOLVER\((.+),\s*(?:true|false),\s*Address::SHC_3BB0A8C1_0x([0-9A-Fa-f]+)\)\s*(\w+);\n',
                 re.M)
INST = re.compile(r'^MACRO_STRUCT_INSTANCE\(Address::SHC_3BB0A8C1_0x[0-9A-Fa-f]+\);\n', re.M)
SPEC = re.compile(r'\n// Constructed with arguments in Global/Init; see StructResolver::ConstructedInstance\.\n'
                  r'template <>\nstruct StructResolver::Instance<.*?\{\};\n', re.S)
MARK = re.compile(r'^// GLOBAL: STRONGHOLDCRUSADER (0x[0-9A-Fa-f]+)\n// .*\n', re.M)
# a qualifier in front (OpenSHC::NAME::ptr) and a line break after `::` (clang-format) are part of the match
USE = re.compile(r'\b((?:\w+::)*?)(\w+)::\s*(instance|ptr)\b(\s*->)?')
TEMPLATE_ARGS = r'(?:[^<>]|<(?:[^<>]|<[^<>]*>)*>)*?'
INIT_EXPLICIT = re.compile(r'template\s+(\S[^;]*?)\s+StructResolver::Instance<' + TEMPLATE_ARGS +
                           r',\s*Address::SHC_3BB0A8C1_0x([0-9A-Fa-f]+)>::instance;')
INIT_CONSTRUCTED = re.compile(r'template <>\n(\S[^\n]*?)\s+StructResolver::ConstructedInstance<' + TEMPLATE_ARGS +
                              r',\s*Address::SHC_3BB0A8C1_0x([0-9A-Fa-f]+)>::instance\(')
SYNTH_NAME = re.compile(r"`(dynamic (?:initializer|atexit destructor) for )'StructResolver::(?:Constructed)?Instance<"
                        r"[^`]*?,(\d+)>::instance''")


def read(p):
    return io.open(p, encoding='utf-8', errors='surrogateescape').read()


def write(p, t):
    io.open(p, 'w', encoding='utf-8', errors='surrogateescape', newline='\n').write(t)


def declarator(type_text, name):
    """`int[9][10]`, NAME -> `int NAME[9][10]`; a plain type -> `T NAME`."""
    t = type_text.strip()
    if '(' in t:
        sys.exit('convert_globals: %s: function-pointer type %r needs a typedef; not handled' % (name, t))
    i = t.find('[')
    return '%s %s%s' % (t[:i].rstrip(), name, t[i:]) if i >= 0 else '%s %s' % (t, name)


def toolchain_env(root):
    tc = os.path.join(ROOT, 'MSVC1400-SP1')  # the toolchain and dependencies of this checkout, the sources of ROOT
    env = dict(os.environ)
    env['PATH'] = os.pathsep.join([os.path.join(tc, 'VC', 'bin'), os.path.join(tc, 'Common7', 'IDE'), env['PATH']])
    env['INCLUDE'] = os.pathsep.join(
        [os.path.join(tc, 'VC', 'include'), os.path.join(tc, 'VC', 'PlatformSDK', 'Include'), os.path.join(root, 'src'),
         os.path.join(root, 'src', 'precomp')] +
        [os.path.join(ROOT, 'dependencies', p) for p in ('recreated/include', 'DXSDK_Aug2007/include', 'pklib',
                                                         'ucp3/include', 'lua/include')])
    return env, os.path.join(tc, 'VC', 'bin', 'cl.exe')


def plain_globals(root):
    """{name: (namespace, address)} of the headers already in plain form."""
    out = {}
    d = os.path.join(root, 'src', 'OpenSHC', 'Globals')
    for f in sorted(os.listdir(d)):
        if f.endswith('.hpp'):
            t = read(os.path.join(d, f))
            m = re.search(r'^// GLOBAL: STRONGHOLDCRUSADER (0x[0-9A-Fa-f]+)\n// (\w+)::(\w+)$', t, re.M)
            if m and 'MACRO_STRUCT_RESOLVER' not in t and m.group(3) == f[:-4]:
                out[f[:-4]] = (m.group(2), int(m.group(1), 16))
    return out


def mangled_names(root, names):
    """{name: mangled name} from one probe compile that includes every converted header and takes each address."""
    env, cl = toolchain_env(root)
    base = os.path.join(ROOT, 'build-RelWithDebInfo')
    if not os.path.isdir(base):
        os.makedirs(base)
    work = tempfile.mkdtemp(dir=base)  # never the system temp folder
    src = ['#include "precomp/pch.h"'] + ['#include "OpenSHC/Globals/%s.hpp"' % n for n in sorted(names)]
    src += ['extern "C" void const* const probe_addresses[] = {'] + ['    &%s::%s,' % (names[n][0], n) for n in sorted(names)]
    src += ['};']
    io.open(os.path.join(work, 'mangle.cpp'), 'w').write('\n'.join(src) + '\n')
    r = subprocess.run([cl, '/nologo', '/c', '/EHsc', '/DOPEN_SHC_DLL', '/DREIMPLEMENTED_CRT=0', '/FAs',
                        '/Famangle.asm', '/Fomangle.obj', 'mangle.cpp'], cwd=work, env=env, capture_output=True,
                       text=True)
    if r.returncode:
        sys.exit('convert_globals: the probe compile failed:\n' + r.stdout[-4000:])
    out = {}
    for m in re.finditer(r'^EXTRN\s+(\?(\w+)@(\w+)@@\S+?):', io.open(os.path.join(work, 'mangle.asm'),
                                                                      errors='replace').read(), re.M):
        if m.group(2) in names and m.group(3) == names[m.group(2)][0]:
            out[m.group(2)] = m.group(1)
    missing = sorted(set(names) - set(out))
    if missing:
        sys.exit('convert_globals: no mangled name for %d globals: %s' % (len(missing), ', '.join(missing[:20])))
    return out


def rewrite_asm(root, dry):
    """Bind every plain global's EQU line (found by its address) to its plain mangled name."""
    plain = plain_globals(root)
    path = os.path.join(root, 'src', 'symbols', 'data.asm')
    asm = read(path)
    by_address = {}
    for m in re.finditer(r'^(\S+) EQU 0*([0-9A-Fa-f]+)h$', asm, re.M):
        by_address[int(m.group(2), 16)] = m.group(1)
    todo = dict((n, v) for n, v in plain.items() if v[1] in by_address)
    lost = sorted(n for n, v in plain.items() if v[1] not in by_address)
    if lost:
        sys.exit('convert_globals: no EQU line in data.asm for: %s' % ', '.join(lost))
    if dry:
        print('data.asm: %d EQU lines to bind' % len(todo))
        return
    mangled = mangled_names(root, todo)
    renames = {}
    for n, (_, address) in todo.items():
        old = by_address[address]
        if old != mangled[n]:
            renames[old] = mangled[n]
    lines = asm.split('\n')
    for i, l in enumerate(lines):
        if l.startswith('PUBLIC ') and l[7:] in renames:
            lines[i] = 'PUBLIC ' + renames[l[7:]]
        else:
            head = l.split(' ', 1)
            if len(head) == 2 and head[0] in renames and head[1].startswith('EQU '):
                lines[i] = renames[head[0]] + ' ' + head[1]
    write(path, '\n'.join(lines))
    print('data.asm: %d EQU lines bound to plain names' % len(renames))


def main(argv):
    dry = '--dry-run' in argv
    args = [a for a in argv if a != '--dry-run']
    root = ROOT
    if '--root' in args:
        i = args.index('--root')
        root = os.path.abspath(args[i + 1])
        del args[i:i + 2]
    if args == ['--asm-only']:
        rewrite_asm(root, dry)
        return 0
    gdir = os.path.join(root, 'src', 'OpenSHC', 'Globals')
    if args == ['--all']:
        names = [f[:-4] for f in sorted(os.listdir(gdir)) if f.endswith('.hpp') and
                 'MACRO_STRUCT_RESOLVER' in read(os.path.join(gdir, f))]
    else:
        names = args
    if not names:
        sys.exit(__doc__)
    items = {}
    for name in names:
        path = os.path.join(gdir, name + '.hpp')
        text = read(path)
        m = RES.search(text)
        if not m:
            sys.exit('convert_globals: %s has no MACRO_STRUCT_RESOLVER line (already converted?)' % name)
        ns = re.search(r'^namespace (\w+) \{', text, re.M).group(1)
        items[name] = dict(name=name, path=path, text=text, ns=ns, type=m.group(1).strip(),
                           address=int(m.group(2), 16), decl=declarator(m.group(1), name))
    by_address = dict((it['address'], n) for n, it in items.items())

    # 2. uses
    arrow = set()
    edits = {}
    for d, dirs, files in os.walk(os.path.join(root, 'src')):
        for f in files:
            if not f.endswith(('.cpp', '.hpp', '.h')):
                continue
            p = os.path.join(d, f)
            t = read(p)
            if '::instance' not in t and '::ptr' not in t:
                continue

            def sub(mm):
                q, n, member, arr = mm.group(1), mm.group(2), mm.group(3), mm.group(4)
                if n not in items:
                    return mm.group(0)
                if member == 'instance':
                    return q + n + (arr or '')
                if arr:
                    arrow.add(n)
                    return q + n + '_ptr' + arr
                return '(&%s%s)' % (q, n)
            new = USE.sub(sub, t)
            if new != t:
                edits[p] = new

    # 3. Global/Init definitions and SYNTHETIC names
    init_edits = {}
    idir = os.path.join(root, 'src', 'OpenSHC', 'Global', 'Init')
    for f in sorted(os.listdir(idir)):
        p = os.path.join(idir, f)
        t = edits.get(p, read(p))
        n0 = t

        def plain_name(address):
            n = by_address.get(int(address, 16))
            if n is None:
                sys.exit('convert_globals: %s defines 0x%s, which is not being converted' % (f, address))
            return '%s::%s' % (items[n]['ns'], n)
        t = INIT_EXPLICIT.sub(lambda mm: '%s %s;' % (mm.group(1), plain_name(mm.group(2))), t)
        t = INIT_CONSTRUCTED.sub(lambda mm: '%s %s(' % (mm.group(1), plain_name(mm.group(2))), t)
        # the PDB names it NS::`dynamic initializer for 'NAME'' (the namespace outside the quotes)
        t = SYNTH_NAME.sub(lambda mm: "%s::`%s'%s''" % tuple(
            [plain_name('%X' % int(mm.group(2))).split('::')[0], mm.group(1)] +
            [plain_name('%X' % int(mm.group(2))).split('::')[1]]), t)
        if 'StructResolver' in t:
            sys.exit('convert_globals: %s still names StructResolver after the rewrite' % f)
        if t != n0:
            init_edits[p] = t
            edits.pop(p, None)

    # 1. headers
    for name, it in items.items():
        body = INST.sub('', it['text'])
        body = SPEC.sub('', body)
        decl = 'extern %s;\n' % it['decl']
        if name in arrow:
            if '[' in it['type']:
                sys.exit('convert_globals: %s::ptr-> on an array type is not handled' % name)
            decl += ('// The resolver\'s `ptr`, kept as a constant pointer: it compiles differently from `(&%s)->`.\n'
                     'extern __declspec(selectany) %s* const %s_ptr = &%s;\n' % (name, it['type'], name, name))
        body = RES.sub(lambda mm: decl, body, count=1)
        body = MARK.sub(lambda mm: '// GLOBAL: STRONGHOLDCRUSADER %s\n// %s::%s\n' % (mm.group(1), it['ns'], name),
                        body, count=1)
        body = body.rstrip('\n') + '\n'
        if 'StructResolver' in body or 'MACRO_STRUCT' in body:
            sys.exit('convert_globals: %s still names the resolver after the rewrite' % name)
        it['new'] = body

    print('%d headers, %d sources with uses rewritten, %d Init files, %d globals keep a NAME_ptr (%s)'
          % (len(items), len(edits), len(init_edits), len(arrow), ', '.join(sorted(arrow))))
    if dry:
        return 0
    for it in items.values():
        write(it['path'], it['new'])
    for p, t in list(edits.items()) + list(init_edits.items()):
        write(p, t)
    rewrite_asm(root, dry)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
