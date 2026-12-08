#!/usr/bin/env python
"""Two identical arms the original keeps apart: does a second call target reproduce the original's code?

    python tools/compiler-internals/icf_arms.py [CASE ...]        cases: updateTribes, BuildingAndStatusMenu

For each case the function's best version is taken from its fork branch (`git show REF:PATH`), written beside
its folder as a scratch file, and compiled twice with quick_diff.py (one /FA compile, no link):

  as-is     both arms call the same function: FgDoCommonTailMerge folds the two identical arms after register
            allocation, so ours has one arm fewer than the original;
  twin      the second arm calls a *different* function with the same signature (any existing one - quick_diff
            replaces call targets by one token, so which one does not matter). Two targets cannot be merged.

If `twin` reproduces the original instruction for instruction, the original's source called two functions with
identical bodies, and its linker folded them into one address (/OPT:ICF). The scratch files are removed again.
The resolver flags in the work tree decide whether the calls are direct; both variants see the same flags.
"""
import io
import os
import re
import subprocess
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
QD = os.path.join(ROOT, 'tools', 'reimplementation-helper', 'batch', 'quick_diff.py')

CASES = {
    'updateTribes': dict(
        ref='fork/improve-r2/units-state',
        path='src/OpenSHC/Map/Units/TribesState/updateTribes.cpp',
        # case 17: and case 18: share one arm in the source; give 18 its own call to another void(int) member
        old=r'case 17:\s*case 18:\s*MACRO_CALL_MEMBER\(TribesState_Func::markTribeAsAnimalTribe, this\)\(\s*'
            r'DAT_CurrentTribeID::instance\);\s*break;',
        new='case 17:\n MACRO_CALL_MEMBER(TribesState_Func::markTribeAsAnimalTribe, this)(DAT_CurrentTribeID::instance);\n'
            ' break;\n case 18:\n MACRO_CALL_MEMBER(TribesState_Func::clearTribe, this)(DAT_CurrentTribeID::instance);\n'
            ' break;',
        also=r'case 17:\s*MACRO_CALL_MEMBER\(TribesState_Func::markTribeAsAnimalTribe, this\)\(\s*'
             r'DAT_CurrentTribeID::instance\);\s*break;\s*case 18:\s*MACRO_CALL_MEMBER\(TribesState_Func::'
             r'markTribeAsAnimalTribe, this\)\(\s*DAT_CurrentTribeID::instance\);\s*break;'),
    'BuildingAndStatusMenu': dict(
        ref='fork/improve-r2/ui-views',
        path='src/OpenSHC/UI/MenuViews/BuildingAndStatusMenu/MenuView_BuildingAndStatusMenu_DoEveryFrame.cpp',
        # the mercenary post arm is the second call to RenderBuildingMenu_RecruitingBuilding (0x0043A8D0); the twin
        # must be a function no other arm of the switch calls, or the twin arm merges with that arm instead
        old=r'(case OpenSHC::DE::SHCDE::IBM_INSIDE_MERCPOST:(?:(?!case ).)*?)'
            r'MACRO_CALL\(OpenSHC::UI::BuildingMenus_Func::RenderBuildingMenu_RecruitingBuilding\)\(\);',
        new=r'\1MACRO_CALL(OpenSHC::UI::BuildingMenus_Func::RenderBuildingMenu_WorkshopWeaponProduction)();'),
}


def quick(path):
    r = subprocess.run([sys.executable, QD, path, '-q'], cwd=ROOT, capture_output=True, text=True,
                       env=dict(os.environ, QD_OUT='icf_arms'))
    m = re.search(r'ratio (\S+)\s+orig (\d+) ours (\d+)', r.stdout + r.stderr)
    return (float(m.group(1)), int(m.group(2)), int(m.group(3))) if m else (r.stdout + r.stderr)[-400:]


def run(name):
    c = CASES[name]
    src = subprocess.run(['git', 'show', '%s:%s' % (c['ref'], c['path'])], cwd=ROOT, capture_output=True,
                         check=True).stdout.decode('utf-8')
    twin, n = re.subn(c['old'], c['new'], src, count=1, flags=re.S)
    if not n:
        sys.exit('%s: the shared arm was not found in %s:%s' % (name, c['ref'], c['path']))
    base = os.path.join(ROOT, c['path'])[:-4]
    out = []
    for label, text in (('as-is', src), ('twin', twin)):
        p = base + '__icf_%s.cpp' % label.replace('-', '')
        io.open(p, 'w', encoding='utf-8', newline='\n').write(text)
        try:
            out.append((label, quick(p)))
        finally:
            os.remove(p)
    print('%s  (%s:%s)' % (name, c['ref'], c['path']))
    for label, r in out:
        if isinstance(r, tuple):
            print('   %-6s quick_diff ratio %.4f   instructions: original %d, ours %d' % ((label,) + r))
        else:
            print('   %-6s FAILED: %s' % (label, r))


def main(argv):
    for name in (argv or sorted(CASES)):
        run(name)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
