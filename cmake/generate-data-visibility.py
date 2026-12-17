"""Generate cmake/data-visibility.txt: per function, the globals it sees beyond a declaration.

    python cmake/generate-data-visibility.py            write cmake/data-visibility.txt
    python cmake/generate-data-visibility.py --check    exit 1 if the committed file differs from what would be
                                                        generated (nothing is written)
    options: --hand FILE   read the kept sections (necessary, hand-written) from FILE instead of the current manifest
             --out FILE    write (or check) FILE instead of cmake/data-visibility.txt

Every global is a plain variable: `extern T NAME;` in src/OpenSHC/Globals/NAME.hpp, which every user includes, and
one definition. The manifest says, per function, what that function's translation unit needs beyond the declaration.

Syntax (one entry per function; `#` starts a comment line; blank lines are ignored):

    OpenSHC::Global::WinMain                    a function (fully qualified, as function-visibility.txt names it)
        DAT_GameState                           its unit defines DAT_GameState
        early DAT_MouseState                    its unit declares DAT_MouseState before any of its functions
        sees COL_DARK_LIME                      its unit holds a definition of COL_DARK_LIME too (selectany)
    const NAME                                  (unindented) a constant whose initializer every user must see

- `NAME` (indented, no keyword): the function sees NAME's definition - its translation unit defines NAME. A global
  is defined exactly once, so a name appears in one such line in the whole file. The function that lists a unit's
  definitions is the unit's owner function: for a proven span its first function with a .cpp (the function
  function-visibility.txt starts the span's entry with), for a piece of code outside the spans the function that
  references the most of its globals (`WinMain` for the last one). Owners are proposed units, not spans (decision
  2 on #570): the image cannot split a unit's pieces. The definition goes at the end of the unit's wrapper, after its
  members, where it changes no code; for a global constructed with arguments it is its Global/Init file.
- `early NAME`: the function's unit declares NAME (includes its Globals header) before its members. The position of
  a declaration changes register allocation (data-units probes), so this is what a function lists when it needs the
  declaration earlier than its own includes give it.
- `sees NAME`: the function's unit holds a definition of NAME as well, so the compiler sees it when it compiles the
  function; every definition of NAME then becomes a `__declspec(selectany)` (COMDAT) one, which is what the struct
  resolver's template definition was in every unit that used the global. Measured to matter for the
  `#pragma pack` union `ColorUnion` (a `short`): an extern one is read with `mov dx, word ptr` and widened later, a
  visible definition gives the original's single `movzx`.
- `const NAME`: a constant the original folded; defined in its header, by no unit. The image cannot show one (a
  folded constant has no address), so the generator writes none.
A function may head several entries (one per section); what they list adds up. A function that needs nothing beyond
the declarations its sources include is not listed at all - which is almost every function: a declaration and a
definition compile alike (probe q2), so "which functions see a global" is otherwise just "who includes the header".

Sections:
  1. definitions             generated from tools/compiler-internals/unit-data/data-map.tsv (data_design.py): the
                             owner functions and the globals their units define, placed by the image evidence
                             (`own`, `own-unit`, `between`, `init-order`), in definition order (initialized data and
                             plain globals by address, then the constructed ones in initializer order)
  2. definitions by fallback generated too: the globals the evidence cannot place, given a home by the fallback rule
                             of data_design.py (`fallback-aggregate`, `-boundary`, `-outlier`); a comment line per
                             global gives the rule
  3. necessary               kept as written: the entries measured to be needed to keep the match of the struct
                             resolver build ("the absolutely necessary list"), each with a comment saying what it
                             restores
  4. hand-written            kept as written; a global defined here is left out of sections 1 and 2
Comment lines directly above an entry of sections 3 and 4 stay with it. The output depends only on the inputs, so two
runs give a byte-identical file. The summary prints the counts per section.
"""
import csv
import importlib.util
import io
import os
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
DATA_MAP = os.path.join(ROOT, 'tools', 'compiler-internals', 'unit-data', 'data-map.tsv')
UNIT_MAP = os.path.join(ROOT, 'tools', 'compiler-internals', 'unit-data', 'unit-map.tsv')
MANIFEST = os.path.join(ROOT, 'cmake', 'data-visibility.txt')

TITLE = '# Generated by cmake/generate-data-visibility.py - edit only the necessary and hand-written sections.'
DEFS = '# == definitions'
FALLBACK = '# == definitions by fallback'
NECESSARY = '# == necessary'
HAND = '# == hand-written'
KEEP = (NECESSARY, HAND)


def load_units_module():
    spec = importlib.util.spec_from_file_location(
        'function_visibility_units', os.path.join(ROOT, 'cmake', 'function-visibility-units.py'))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def tree_functions(fvu):
    out = {}
    base = os.path.join(ROOT, 'src', 'OpenSHC')
    for d, dirs, files in os.walk(base):
        dirs.sort()
        for f in sorted(files):
            if f.endswith('.cpp'):
                for address, name, _ in fvu.marked_functions(fvu.read(os.path.join(d, f))):
                    out.setdefault(address, name)
    return out


def read_kept(path):
    """{section header: [(comment lines, head line, [indented lines])]} of the sections kept as written."""
    out = dict((k, []) for k in KEEP)
    if not os.path.exists(path):
        return out
    lines = io.open(path, encoding='utf-8').read().splitlines()
    generated = bool(lines) and lines[0] == TITLE
    cur = HAND if not generated else None
    comments = []
    for line in lines:
        text = line.strip()
        if text.startswith('# =='):
            cur = next((k for k in KEEP if text.startswith(k)), None)
            comments = []
            continue
        if cur is None or not text:
            continue
        if text.startswith('#'):
            comments.append(line.rstrip())
            continue
        if line.startswith((' ', '\t')):
            if not out[cur] or out[cur][-1][1].startswith('const '):
                sys.exit('%s: an indented line must follow a function: %s' % (path, text))
            out[cur][-1][2].append(text)
        else:
            out[cur].append((comments, text, []))
            comments = []
    return out


def main(argv):
    check = '--check' in argv
    hand_path = argv[argv.index('--hand') + 1] if '--hand' in argv else MANIFEST
    out_path = argv[argv.index('--out') + 1] if '--out' in argv else MANIFEST

    functions = tree_functions(load_units_module())
    um = list(csv.DictReader(io.open(UNIT_MAP, encoding='utf-8'), delimiter='\t'))
    span_members = {}
    for r in um:
        if r['proven_span'] != '0':
            span_members.setdefault(r['proven_span'], []).append(int(r['address'], 16))
    rows = list(csv.DictReader(io.open(DATA_MAP, encoding='utf-8'), delimiter='\t'))
    kept = read_kept(hand_path)
    known = set(r['name'] for r in rows)
    hand_defined = set(n for _, head, names in kept[HAND] for n in names if ' ' not in n)
    hand_defined.update(head.split()[1] for _, head, _ in kept[HAND] if head.startswith('const '))

    def owner_name(row):
        a = int(row['owner_function'], 16) if row['owner_function'] else None
        if a in functions:
            return functions[a]
        if row['owner'].startswith('span '):  # the span's first function with a .cpp, as function-visibility.txt
            for m in sorted(span_members[row['owner'].split()[1]]):
                if m in functions:
                    return functions[m]
        return None

    sections = {DEFS: {}, FALLBACK: {}}
    homeless = []
    for r in rows:
        if r['name'] in hand_defined:
            continue
        name = owner_name(r) if r['owner'] else None
        if name is None:
            homeless.append(r)
            continue
        sec = FALLBACK if r['evidence'].startswith('fallback') else DEFS
        sections[sec].setdefault((int(r['owner_function'] or '0', 16), name, r['owner']), []).append(r)

    out = [TITLE,
           '# Inputs: tools/compiler-internals/unit-data/data-map.tsv (data_design.py: the image\'s .data/.bss layout',
           '# fitted to the code units), the FUNCTION markers of src/OpenSHC. Syntax: see this generator\'s docstring.']
    counts = {}
    for sec, title in ((DEFS, ' (owner function, indented the globals its unit defines, in definition order)'),
                       (FALLBACK, ' (globals the evidence cannot place; the comment gives the fallback rule)')):
        out += ['', sec + title]
        n = 0
        for (address, name, owner), rs in sorted(sections[sec].items()):
            plain = sorted((r for r in rs if not r['init']), key=lambda r: int(r['address'], 16))
            init = sorted((r for r in rs if r['init']), key=lambda r: int(r['init'], 16))
            if sec == DEFS:
                kinds = {}
                for r in rs:
                    kinds[r['evidence']] = kinds.get(r['evidence'], 0) + 1
                out.append('# %s: %d globals (%s)' % (owner, len(rs),
                                                      ', '.join('%s %d' % kv for kv in sorted(kinds.items()))))
            else:
                out.extend('# %s 0x%s %s: %s' % (r['name'], r['address'].upper(), r['section'], r['evidence'])
                           for r in plain + init)
            out.append(name)
            out.extend('    ' + r['name'] for r in plain + init)
            n += len(rs)
        counts[sec] = n
    if homeless:
        out += ['', '# == no home (no owner function has a .cpp; settle in the hand-written section)']
        out.extend('#   %s 0x%s %s' % (r['name'], r['address'].upper(), r['evidence']) for r in homeless)
    for sec, title in ((NECESSARY, ' (measured: what keeps the match of the struct resolver build; edit here)'),
                       (HAND, ' (overrides the generated sections; edit here)')):
        out += ['', sec + title]
        for comments, head, names in kept[sec]:
            out.extend(comments)
            out.append(head)
            out.extend('    ' + n for n in names)
    text = '\n'.join(out) + '\n'

    defined = {}
    for sec in (NECESSARY, HAND):
        for _, head, names in kept[sec]:
            for n in names:
                if ' ' not in n:
                    defined[n] = defined.get(n, 0) + 1
    unknown = sorted(set(n.split()[-1] for sec in KEEP for _, head, names in kept[sec] for n in names) - known)
    if unknown:
        sys.exit('generate-data-visibility: names without a Globals header: ' + ', '.join(unknown))
    twice = sorted(n for n, c in defined.items() if c > 1)
    if twice:
        sys.exit('generate-data-visibility: globals defined twice in the kept sections: ' + ', '.join(twice))
    early = sum(1 for sec in KEEP for _, _, names in kept[sec] for n in names if n.startswith('early '))
    print('generate-data-visibility: %d globals: %d defined by evidence, %d by fallback, %d by hand, %d without a home; '
          '%d necessary entries (%d early)' % (len(rows), counts[DEFS], counts[FALLBACK], len(hand_defined & known),
                                               len(homeless), len(kept[NECESSARY]), early))
    if check:
        current = io.open(out_path, encoding='utf-8').read() if os.path.exists(out_path) else ''
        if current != text:
            print('generate-data-visibility: %s is out of date' % os.path.relpath(out_path, ROOT))
            return 1
        return 0
    io.open(out_path, 'w', encoding='utf-8', newline='\n').write(text)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
