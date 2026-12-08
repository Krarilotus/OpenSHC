#!/usr/bin/env bash
# Drop test: with visibility units ON, do the manifest entries Update* -> xyAreValid / isAIPlayer /
# getBuildingResourceAmountByUid change anything? Builds twice in the idle units-update worktree and compares.
set -u
WT=/s/Projects/UCP/OpenSHC-r2-units-update
WTW='S:\Projects\UCP\OpenSHC-r2-units-update'
OUT=/d/Downloads/openshc-design/droptest
OUTW='D:\Downloads\openshc-design\droptest'
export PYTHONIOENCODING=utf-8
mkdir -p $OUT
cd $WT || exit 1
mkdir -p tmp
cp cmake/openshc-sources.txt.local tmp/sources.before-droptest

for n in Trebuchet Spearman QuarryWorker Pikeman Miller Innkeeper CrusaderArcher Catapult; do
  f=src/OpenSHC/Map/Units/Update$n.cpp
  grep -qx "$f" cmake/openshc-sources.txt.local || echo "$f" >> cmake/openshc-sources.txt.local
done
f=src/OpenSHC/UI/MenuItems/Roundtable/MenuItemActionHandler_Roundtable_Main.cpp
grep -qx "$f" cmake/openshc-sources.txt.local || echo "$f" >> cmake/openshc-sources.txt.local
python tools/reimplementation-helper/batch/enable_local_functions.py | tail -1

configure() {
  powershell -NoProfile -Command "Set-Location '$WTW'; \$env:PATH='$WTW\\MSVC1400-SP1\\VC\\bin;'+\$env:PATH; & cmake -DOPENSHC_FUNCTION_VISIBILITY_UNITS=$1 build-RelWithDebInfo *> tmp\\droptest-cfg.log; exit \$LASTEXITCODE"
}

configure ON
echo "== build A (manifest as committed)"; date +%H:%M
python tools/reimplementation-helper/batch/build_parallel.py -j 3 2>&1 | tail -3
python tools/reimplementation-helper/batch/reccmp_report.py --run save "$OUTW\\on_with.json" | tail -1
grep -c . build-RelWithDebInfo/function-visibility-units/units.cmake

python - <<'EOF'
import io
p = 'cmake/function-visibility.txt'
lines = io.open(p, encoding='utf-8').read().split('\n')
DROP = ('::xyAreValid', '::isAIPlayer', '::getBuildingResourceAmountByUid')
out, block, dropped = [], [], 0


def flush():
    global block
    if block and len(block) > 1:
        out.extend(block)
    elif block and (block[0].lstrip().startswith('#') or not block[0].strip()):
        out.extend(block)
    block = []


for line in lines:
    if line and line[0] not in ' \t' or not line.strip():
        flush()
        block = [line]
        if not line.strip() or line.startswith('#'):
            flush()
        continue
    caller = block[0] if block else ''
    if line.strip().endswith(DROP) and ('::Map::Units::Update' in caller or 'Roundtable_Main' in caller):
        dropped += 1
        continue
    block.append(line)
flush()
io.open(p, 'w', encoding='utf-8', newline='\n').write('\n'.join(out))
print('dropped entries:', dropped)
EOF
git diff --stat -- cmake/function-visibility.txt | tail -1

configure ON
echo "== build B (22 entries dropped)"; date +%H:%M
python tools/reimplementation-helper/batch/build_parallel.py -j 3 2>&1 | tail -3
python tools/reimplementation-helper/batch/reccmp_report.py --run save "$OUTW\\on_without.json" | tail -1
python tools/reimplementation-helper/batch/reccmp_report.py cmp "$OUTW\\on_with.json" > $OUT/cmp.txt 2>&1
tail -40 $OUT/cmp.txt

# restore
git checkout -- cmake/function-visibility.txt
cp tmp/sources.before-droptest cmake/openshc-sources.txt.local
python tools/reimplementation-helper/batch/enable_local_functions.py | tail -1
configure OFF
echo "== restored"; date +%H:%M; git status --short | grep -v "Globals/\|func.hpp\|^??" | head
