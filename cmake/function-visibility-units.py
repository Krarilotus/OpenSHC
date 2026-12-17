"""Generate the translation units that cmake/function-visibility.txt asks for.

    python cmake/function-visibility-units.py ROOT MANIFEST SOURCES_LIST OUT_DIR
        [--data DATA_MANIFEST --asm DATA_ASM [--define DEFINE_LIST] [--declarations-first]] [--no-groups]

Called by CMakeLists.txt when OPENSHC_FUNCTION_VISIBILITY_UNITS is ON. The manifest lists, per caller, the callees
whose bodies the caller must see when it is compiled. A function can be defined only once, so every caller and callee
joined by an entry ends up in one group, and each group becomes one wrapper file that #includes its members' .cpp
files. The build then compiles the wrappers instead of the members, and the members leave the /GL list.

ROOT          the source tree (CMAKE_SOURCE_DIR)
MANIFEST      cmake/function-visibility.txt
SOURCES_LIST  a file with the build's OpenSHC sources, one per line, as CMake has them
OUT_DIR       where the wrappers and units.cmake are written (in the build tree)

Manifest syntax, one name per line (fully qualified, as the definition in the .cpp spells it):

    # a comment (also indented); blank lines are ignored
    inline OpenSHC::Rendering::ViewportRenderState::xyAreValid          header function (declaration only)
    OpenSHC::Map::Units::UnitsState::UpdateHunter                       caller: starts an entry
        OpenSHC::Map::Units::UnitsState::findHuntingTarget              unit-mate: joins the caller's group
        inline OpenSHC::Synchrony::GameSynchronyState::isAIPlayer        sees a header function

- An unindented name starts an entry; the indented names below it are the callees whose bodies it must see.
  A plain callee joins the caller's group (one wrapper for both).
- `inline NAME` marks NAME as a header function: a function the original defined in a header, so every unit that
  used it saw its body without becoming one unit with it. Unindented it only declares that; indented under a caller
  it declares it and says that the caller sees it. Once NAME is a header function anywhere in the manifest, a plain
  indented mention of it means "sees" as well, never "joins".
- A header function never joins two groups. Its .cpp is #included at the top of every wrapper that has a member
  listed as seeing it, so listing it under any member of a unit gives the whole unit its body. A caller that is in
  no group gets a wrapper of its own with the include. The header function's .cpp also stays in the normal source
  list, so it is still built when no wrapper includes it.
- That is only legal C++ when the definition is `inline`: the definition line after the FUNCTION marker must say
  `inline`, otherwise the generator stops with an error. A header function cannot be a caller with unit-mates.

A manifest without `inline` lines and comments means what it meant before header functions existed, and gives the
same wrappers and units.cmake.

units.cmake sets OPENSHC_VISIBILITY_UNIT_FILES (the wrappers) and OPENSHC_VISIBILITY_MEMBER_FILES (the sources they
replace, spelled as in SOURCES_LIST). Only sources in the build are grouped; an entry whose caller or callee is not
in the build simply has no effect.

Two things would break a wrapper:
- a .cpp included twice: groups are formed over files, not functions, so a file that defines several listed
  functions lands in exactly one group;
- two members defining the same internal-linkage name (a file-scope `static`, or anything in an anonymous
  namespace): such a group is not wrapped, its files build as before, and the clash is printed. The check reads the
  source line by line rather than parsing it, so a `{` or `}` inside a string literal or a comment can hide a
  static from it. A clash it misses is not silent: the wrapper then fails to compile (C2084, function already has a
  body). The header functions a wrapper includes take part in the check.

Names in the manifest that no .cpp in the build defines are skipped, and their count and names are printed.

Global data (--data, --asm, --define, --declarations-first): every global is a plain variable - `extern DECL;` under
`// GLOBAL: ...` / `// NS::NAME` in src/OpenSHC/Globals/NAME.hpp - and cmake/data-visibility.txt says, per function,
what its translation unit needs beyond that declaration (syntax: see cmake/generate-data-visibility.py). DEFINE_LIST
(cmake/data-definitions.txt.local, never committed) says which globals this build defines, one name per line or `*`
for all; it is the switch the struct resolver flags were: a global the build does not define is the original game's
memory, bound by its EQU line in DATA_ASM.
- A defined global goes into the wrapper of the unit that compiles the function listing it (its owner), after the
  members, where a definition changes no code: its header is included and `namespace NS { DECL; }` written, or, for
  a global defined in a Global/Init file (constructed, with or without arguments), that file is included. Manifest
  order is definition order, so the dynamic initializers of one unit run in the original's order. A file holding an
  owner but in no group gets a wrapper of its own. A global whose owner is not in the build, whose unit cannot be
  wrapped (internal names clash), or any global with --no-groups goes into data_definitions.cpp.
- The Global/Init files that define globals always leave the source list (they are listed with the members), so a
  global the build does not define has no definition at all.
- `early NAME` under a function: its unit's wrapper includes NAME's header before the members, ahead of everything
  else, in manifest order. --declarations-first then adds, for every unit of more than one file, every other
  Globals header its members include, in address order.
- DATA_ASM is copied to OUT_DIR/data.asm without the PUBLIC and EQU lines of the defined globals (a definition and
  an absolute symbol of the same name would clash at link time); units.cmake sets OPENSHC_DATA_SYMBOLS_FILE to it.
- Two Globals headers with one address stop the generator. This replaces the run-time check of
  StructResolver::initialize ("resolved more than once").
- `const NAME` lines define nothing: such a constant is defined in its header.
--no-groups ignores the function entries (debug builds keep one file per function) and puts every definition into
data_definitions.cpp.
"""
import io
import os
import re
import sys

MARK = re.compile(r'// FUNCTION: STRONGHOLDCRUSADER (0x[0-9A-Fa-f]+)[^\n]*\n')
NAMESPACE = re.compile(r'namespace\s+(\w+)\s*\{|(\{)|\}')
DEFINITION = re.compile(r'([\w:]+)\s*\(')
INLINE = 'inline '


def read(path):
    return io.open(path, encoding='utf-8', errors='replace').read()


def marked_functions(text):
    """[(address, fully qualified name, text between the marker and the name)] for the functions marked in TEXT,
    the names as the definitions spell them."""
    out = []
    for m in MARK.finditer(text):
        stack = []  # namespace name, or None for any other brace
        for t in NAMESPACE.finditer(text, 0, m.start()):
            if t.group(1) or t.group(2):
                stack.append(t.group(1))
            elif stack:
                stack.pop()
        d = DEFINITION.search(text, m.end())
        if d:
            out.append((int(m.group(1), 16), '::'.join([n for n in stack if n] + [d.group(1)]),
                        text[m.end():d.start()]))
    return out


def defined_names(text):
    """Fully qualified names of the functions marked in TEXT, as the definitions spell them."""
    return [name for _, name, _ in marked_functions(text)]


def is_inline_definition(text, name):
    """True when the definition of NAME in TEXT (the line after its FUNCTION marker) is declared `inline`."""
    for _, n, prefix in marked_functions(text):
        if n == name:
            return re.search(r'\binline\b', prefix) is not None
    return False


def internal_names(text):
    """Names with internal linkage defined at file scope: `static` definitions directly inside namespaces, and
    whatever an anonymous namespace defines at its own top level. Comments and strings are not stripped: a false
    hit only makes a group fall back to separate files, and a brace inside one can hide a name (see the module
    docstring)."""
    names = set()
    stack = []  # one entry per open brace: 'ns', 'anon' or 'block'
    decl = re.compile(r'^(?:static\s+)?(?:[\w:<>,*&]+\s+)+[*&]*(\w+)\s*(?:\(|=|\[|;)')
    for raw in text.splitlines():
        line = raw.strip()
        if line.startswith(('//', '#')):
            continue
        at_ns_scope = all(k in ('ns', 'anon') for k in stack)
        if at_ns_scope:
            m = decl.match(line)
            if m and (line.startswith('static') or (stack and stack[-1] == 'anon')):
                names.add(m.group(1))
        for tok in re.finditer(r'namespace\s+\w+\s*\{|namespace\s*\{|\{|\}', line):
            t = tok.group(0)
            if t == '}':
                if stack:
                    stack.pop()
            elif t.startswith('namespace'):
                stack.append('anon' if re.match(r'namespace\s*\{', t) else 'ns')
            else:
                stack.append('block')
    return names


def parse_manifest(manifest):
    """(entries, headers): entries is [(caller, [(callee, marked inline)])] in file order, headers the set of names
    marked `inline` anywhere."""
    entries, headers, cur = [], set(), None
    for number, line in enumerate(io.open(manifest, encoding='utf-8'), 1):
        text = line.strip()
        if not text or text.startswith('#'):
            continue
        inline = text.startswith(INLINE)
        name = text[len(INLINE):].strip() if inline else text
        if inline:
            headers.add(name)
        if line.startswith((' ', '\t')):
            if cur is None:
                sys.exit('%s:%d: an indented callee before any caller; each entry starts with an unindented caller'
                         % (manifest, number))
            if cur is False:
                sys.exit('%s:%d: an indented line under an unindented `inline` declaration; callees belong under a '
                         'caller' % (manifest, number))
            cur[1].append((name, inline))
        elif inline:
            cur = False  # a declaration takes no indented lines
        else:
            cur = (name, [])
            entries.append(cur)
    return entries, headers


GLOBAL_MARK = re.compile(r'^// GLOBAL: STRONGHOLDCRUSADER (0x[0-9A-Fa-f]+)\n// ([\w:<>, \[\]]+)$', re.M)
PLAIN_DECL = re.compile(r'^extern (?!__declspec)(.+);$', re.M)
GLOBALS_INCLUDE = re.compile(r'^\s*#include\s+"OpenSHC/Globals/(\w+)\.hpp"', re.M)
INIT_DEFINITION = re.compile(r'(\w+)::(\w+)\s*[;(]')


def globals_headers(root):
    """({name: (namespace, declarator, address)} for the plain globals, {address: [header names]} for all)."""
    converted, by_address = {}, {}
    d = os.path.join(root, 'src', 'OpenSHC', 'Globals')
    for f in sorted(os.listdir(d)):
        if not f.endswith('.hpp'):
            continue
        text = read(os.path.join(d, f))
        m = GLOBAL_MARK.search(text)
        if not m:
            continue
        address = int(m.group(1), 16)
        by_address.setdefault(address, []).append(f[:-4])
        decl = PLAIN_DECL.search(text)
        if decl and 'MACRO_STRUCT_RESOLVER' not in text:
            ns = re.search(r'^namespace (\w+) \{', text, re.M)
            converted[f[:-4]] = (ns.group(1) if ns else '', decl.group(1), address)
    return converted, by_address


def init_definitions(root, converted):
    """{global: Global/Init file (relative to ROOT, '/'-separated)} for the globals defined there (constructed
    with arguments or default-constructed: the line at column 0 that names NS::NAME followed by `(` or `;`)."""
    out = {}
    d = os.path.join(root, 'src', 'OpenSHC', 'Global', 'Init')
    for f in sorted(os.listdir(d)):
        if not f.endswith('.cpp'):
            continue
        rel = 'src/OpenSHC/Global/Init/' + f
        for line in read(os.path.join(d, f)).splitlines():
            if not line or line[0] in ' \t/#}':
                continue
            for m in INIT_DEFINITION.finditer(line):
                n = m.group(2)
                if n in converted and converted[n][0] == m.group(1):
                    if n in out and out[n] != rel:
                        sys.exit('data-visibility: %s is defined in two Init files (%s, %s)' % (n, out[n], rel))
                    out[n] = rel
                    break
    return out


def parse_data_manifest(path):
    """(owner, order, consts, early, sees): {global: function whose unit defines it}, the globals in manifest
    order, the `const` names, {function: [globals its unit declares before its members]}, {function: [globals whose
    definition its unit sees]}."""
    owner, order, consts, early, sees, cur = {}, [], set(), {}, {}, None
    for number, line in enumerate(io.open(path, encoding='utf-8'), 1):
        text = line.strip()
        if not text or text.startswith('#'):
            continue
        if line.startswith((' ', '\t')):
            if cur is None:
                sys.exit('%s:%d: an indented line before any function' % (path, number))
            words = text.split()
            if len(words) == 2 and words[0] == 'early':
                early.setdefault(cur, []).append(words[1])
            elif len(words) == 2 and words[0] == 'sees':
                sees.setdefault(cur, []).append(words[1])
            elif len(words) == 1:
                if text in owner:
                    sys.exit('%s:%d: %s is defined by two units (%s and %s)' % (path, number, text, owner[text], cur))
                owner[text] = cur
                order.append(text)
            else:
                sys.exit('%s:%d: unknown line kind: %s' % (path, number, text))
        elif text.startswith('const '):
            consts.add(text.split()[1])
            cur = None
        else:
            cur = text
    return owner, order, consts, early, sees


def declarations_text(names):
    if not names:
        return ''
    return ('// Globals declared before the members (cmake/data-visibility.txt):\n' +
            ''.join('#include "OpenSHC/Globals/%s.hpp"\n' % n for n in names))


def selectany_definition(n, converted):
    """`__declspec(selectany) DECL = INIT;`: a COMDAT definition, so that several units may define the global."""
    ns, decl, _ = converted[n]
    if '[' in decl:
        init = '{}'
    else:
        init = '%s()' % decl[:decl.rindex(' ')].strip()
    return 'namespace %s { __declspec(selectany) %s = %s; }\n' % (ns, decl, init)


def definitions_text(names, converted, init_file, root, selectany=(), title='this unit defines'):
    """The definitions, in manifest order: the Init file of a constructed global, `namespace NS { DECL; }` else, or a
    selectany definition for a global some function `sees`."""
    text = '// Globals %s (cmake/data-visibility.txt):\n' % title
    for n in names:
        if n in selectany:
            if n in init_file:
                sys.exit('data-visibility: %s is defined in a Global/Init file; `sees` is not possible for it' % n)
            text += '#include "OpenSHC/Globals/%s.hpp"\n' % n + selectany_definition(n, converted)
        elif n in init_file:
            text += '#include "%s"\n' % os.path.join(root, init_file[n]).replace(os.sep, '/')
        else:
            text += '#include "OpenSHC/Globals/%s.hpp"\nnamespace %s { %s; }\n' % (n, converted[n][0], converted[n][1])
    return text


def main(argv):
    def option(flag):
        if flag in argv:
            i = argv.index(flag)
            value = argv[i + 1]
            del argv[i:i + 2]
            return value
        return None
    argv = list(argv)
    data_manifest, data_asm, define_list = option('--data'), option('--asm'), option('--define')
    flags = dict((f, f in argv) for f in ('--no-groups', '--declarations-first'))
    argv = [a for a in argv if a not in flags]
    no_groups, declarations_first = flags['--no-groups'], flags['--declarations-first']
    root, manifest, sources_list, out_dir = argv
    root = os.path.abspath(root)
    sources = [l.strip() for l in io.open(sources_list, encoding='utf-8') if l.strip()]

    def key(path):
        return os.path.normcase(os.path.abspath(os.path.join(root, path)))
    in_build = dict((key(s), s) for s in sources)

    where = {}  # qualified name -> source entry
    for d, _, files in os.walk(os.path.join(root, 'src', 'OpenSHC')):
        for f in files:
            if f.endswith('.cpp'):
                p = os.path.join(d, f)
                if os.path.normcase(os.path.abspath(p)) in in_build:
                    for n in defined_names(read(p)):
                        where.setdefault(n, in_build[os.path.normcase(os.path.abspath(p))])

    entries, headers = parse_manifest(manifest)

    # Header functions must be defined `inline`, and are never grouped.
    not_inline = sorted(h for h in headers if h in where and not is_inline_definition(read(os.path.join(root, where[h])), h))
    if not_inline:
        sys.exit('function-visibility: header functions must be defined `inline` in their .cpp (the definition line '
                 'after the FUNCTION marker), or a wrapper that includes them would define them twice: %s'
                 % '; '.join('%s (%s)' % (h, where[h]) for h in not_inline))
    bad_callers = sorted(set(c for c, callees in entries if c in headers and any(n not in headers for n, _ in callees)))
    if bad_callers:
        sys.exit('function-visibility: a header function cannot have unit-mates, it is never part of a group: %s'
                 % ', '.join(bad_callers))
    header_files = set(where[h] for h in headers if h in where)

    # Global data: which plain globals this build defines, and in which file's unit.
    converted, by_address = globals_headers(root) if data_manifest else ({}, {})
    twice = sorted('0x%08X (%s)' % (a, ', '.join(n)) for a, n in by_address.items() if len(n) > 1)
    if twice:
        sys.exit('data-visibility: two Globals headers name one address: %s' % '; '.join(twice))
    init_file = init_definitions(root, converted) if data_manifest else {}
    data_owner, data_order, data_consts, data_early, data_sees = (parse_data_manifest(data_manifest) if data_manifest
                                                                  else ({}, [], set(), {}, {}))
    wanted = set()
    if define_list and os.path.exists(define_list):
        for line in io.open(define_list, encoding='utf-8'):
            text = line.split('#', 1)[0].strip()
            if text == '*':
                wanted.update(converted)
            elif text:
                wanted.add(text)
    unknown = sorted(n for n in wanted if n not in converted)
    if unknown:
        print('data-visibility: %d names in %s are not converted globals and are skipped: %s'
              % (len(unknown), define_list, ', '.join(unknown)))
    rank = dict((n, i) for i, n in enumerate(data_order))
    defined = sorted((n for n in wanted if n in converted and n not in data_consts),
                     key=lambda n: (rank.get(n, len(rank)), n))
    # The Init files that define globals are definitions, not sources of their own: they leave the source list
    # whether or not this build defines their global (one it does not define is the game's memory).
    init_sources = set(in_build[key(f)] for f in init_file.values() if key(f) in in_build)
    defs_by_file, orphans = {}, []
    for n in defined:
        owner = data_owner.get(n)
        if owner in where and not no_groups and where[owner] not in header_files:
            defs_by_file.setdefault(where[owner], []).append(n)
        else:
            orphans.append(n)
    # `sees NAME`: the function's unit holds a definition of NAME too; then every definition of NAME is a selectany
    # (COMDAT) one, as the struct resolver's template definition was in every unit that used it.
    seen_globals = set(n for names in data_sees.values() for n in names if n in defined)
    sees_by_file = {}
    for function, names in data_sees.items():
        if function in where and not no_groups and where[function] not in header_files:
            sees_by_file.setdefault(where[function], []).extend(n for n in names if n in seen_globals)
    early_by_file = {}
    for function, names in data_early.items():
        if function in where and not no_groups and where[function] not in header_files:
            early_by_file.setdefault(where[function], []).extend(n for n in names if n in converted)

    parent = {}

    def find(x):
        parent.setdefault(x, x)
        while parent[x] != x:
            parent[x] = parent[parent[x]]
            x = parent[x]
        return x
    missing = set()
    sees = {}  # member file -> set of header files it sees
    for caller, callees in ([] if no_groups else entries):
        names = [caller] + [n for n, _ in callees]
        missing.update(n for n in names if n not in where)
        if caller not in where:
            continue
        for c, _ in callees:
            if c not in where or where[c] == where[caller]:
                continue
            if c in headers:
                find(where[caller])  # the caller gets a wrapper, alone if no entry joins it to others
                sees.setdefault(where[caller], set()).add(where[c])
            else:
                parent[find(where[caller])] = find(where[c])
    if missing:
        print('function-visibility: %d names have no .cpp in this build and are skipped: %s'
              % (len(missing), ', '.join(sorted(missing))))
    grouped_headers = sorted(f for f in header_files if f in parent)
    if grouped_headers:
        sys.exit('function-visibility: the .cpp of a header function is also a member of a group (another function '
                 'of that file is listed as a caller or unit-mate): %s' % ', '.join(grouped_headers))
    for f in list(defs_by_file) + list(early_by_file) + list(sees_by_file):
        find(f)  # a file whose unit defines or declares globals gets a wrapper, alone if no entry joins it to others
    groups = {}
    for f in list(parent):
        if f not in init_sources:
            groups.setdefault(find(f), []).append(f)

    if not os.path.isdir(out_dir):
        os.makedirs(out_dir)
    units, members = [], []
    order = dict((s, i) for i, s in enumerate(sources))
    with_headers = with_defs = with_early = 0
    for g in sorted((sorted(g, key=order.get) for g in groups.values()), key=lambda g: order[g[0]]):
        included = sorted(set(h for f in g for h in sees.get(f, ())), key=order.get)
        defined_here = [n for f in g for n in defs_by_file.get(f, ())]
        seen, clash = {}, []
        for f in included + g + [init_file[n] for n in defined_here if n in init_file]:
            for n in internal_names(read(os.path.join(root, f))):
                if n in seen:
                    clash.append('%s (%s and %s)' % (n, seen[n], f))
                seen.setdefault(n, f)
        if clash:
            print('function-visibility: not grouping %d files, internal names clash: %s' % (len(g), '; '.join(clash)))
            orphans.extend(defined_here)
            continue
        # explicit `early` names first, in manifest order; then, with --declarations-first, every other global
        # the members include, in address order
        early = []
        for f in g:
            early.extend(n for n in early_by_file.get(f, ()) if n not in early)
        if declarations_first and len(g) > 1:
            rest = set()
            for f in g:
                rest.update(n for n in GLOBALS_INCLUDE.findall(read(os.path.join(root, f))) if n in converted)
            early += sorted(rest - set(early), key=lambda n: (converted[n][2], n))
        path = os.path.join(out_dir, 'unit_%03d.cpp' % len(units)).replace(os.sep, '/')
        text = '// Generated from cmake/function-visibility.txt by cmake/function-visibility-units.py. Do not edit.\n'
        text += declarations_text(early)
        with_early += bool(early)
        if included:
            text += '// Header functions (defined inline), seen by members of this unit:\n'
            text += ''.join('#include "%s"\n' % os.path.join(root, f).replace(os.sep, '/') for f in included)
            with_headers += 1
        if included or early:
            text += '// Members:\n'
        text += ''.join('#include "%s"\n' % os.path.join(root, f).replace(os.sep, '/') for f in g)
        if defined_here:
            text += definitions_text(defined_here, converted, init_file, root, seen_globals)
            with_defs += 1
        seen_here = sorted(set(n for f in g for n in sees_by_file.get(f, ())) - set(defined_here),
                           key=lambda n: (rank.get(n, len(rank)), n))
        if seen_here:
            text += definitions_text(seen_here, converted, init_file, root, seen_globals, 'this unit sees (selectany)')
        if not os.path.exists(path) or read(path) != text:  # unchanged wrappers keep their timestamps
            io.open(path, 'w', encoding='utf-8', newline='\n').write(text)
        units.append(path)
        members.extend(g)
    data_files = []
    if orphans:
        path = os.path.join(out_dir, 'data_definitions.cpp').replace(os.sep, '/')
        text = '// Generated from cmake/data-visibility.txt by cmake/function-visibility-units.py. Do not edit.\n'
        text += definitions_text(orphans, converted, init_file, root, seen_globals)
        if not os.path.exists(path) or read(path) != text:
            io.open(path, 'w', encoding='utf-8', newline='\n').write(text)
        data_files.append(path)
    symbols_file = ''
    if data_asm:
        defined_addresses = set(converted[n][2] for n in defined)
        lines = io.open(data_asm, encoding='utf-8').read().split('\n')
        drop = set()
        for line in lines:
            m = re.match(r'^(\S+) EQU 0*([0-9A-Fa-f]+)h$', line)
            if m and int(m.group(2), 16) in defined_addresses:
                drop.add(m.group(1))
        kept = [l for l in lines if not (l.split(' ', 1)[0] in drop or l.startswith('PUBLIC ') and l[7:] in drop)]
        symbols_file = os.path.join(out_dir, 'data.asm').replace(os.sep, '/')
        text = '\n'.join(kept)
        if not os.path.exists(symbols_file) or read(symbols_file) != text:
            io.open(symbols_file, 'w', encoding='utf-8', newline='\n').write(text)
    with io.open(os.path.join(out_dir, 'units.cmake'), 'w', encoding='utf-8', newline='\n') as o:
        o.write('set(OPENSHC_VISIBILITY_UNIT_FILES\n%s)\n' % ''.join('    "%s"\n' % u for u in units + data_files))
        o.write('set(OPENSHC_VISIBILITY_MEMBER_FILES\n%s)\n' % ''.join(
            '    "%s"\n' % m for m in members + sorted(init_sources, key=order.get)))
        o.write('set(OPENSHC_DATA_SYMBOLS_FILE "%s")\n' % symbols_file)
    print('function-visibility: %d units holding %d source files' % (len(units), len(members)))
    if headers:
        print('function-visibility: %d header functions (%d in this build), included by %d units'
              % (len(headers), len(header_files), with_headers))
    if data_manifest:
        print('data-visibility: %d plain globals, %d defined by this build: %d in %d unit wrappers, %d in '
              'data_definitions.cpp; %d Init files are definitions; %d units declare globals before their members%s'
              % (len(converted), len(defined), len(defined) - len(orphans), with_defs, len(orphans),
                 len(init_sources), with_early, ' (declarations first)' if declarations_first else ''))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
