#!/usr/bin/env bash
# Follow-up to droptest.sh: are xyAreValid and isAIPlayer enough as `inline` definitions (the header state)?
# Same build list and manifest as build A of droptest.sh, only the two definitions get `inline`.
set -u
WT=/s/Projects/UCP/OpenSHC-r2-units-update
WTW='S:\Projects\UCP\OpenSHC-r2-units-update'
OUT=/d/Downloads/openshc-design/droptest
OUTW='D:\Downloads\openshc-design\droptest'
export PYTHONIOENCODING=utf-8
cd $WT || exit 1
cp cmake/openshc-sources.txt.local tmp/sources.before-droptest2
for n in Trebuchet Spearman QuarryWorker Pikeman Miller Innkeeper CrusaderArcher Catapult; do
  f=src/OpenSHC/Map/Units/Update$n.cpp
  grep -qx "$f" cmake/openshc-sources.txt.local || echo "$f" >> cmake/openshc-sources.txt.local
done
f=src/OpenSHC/UI/MenuItems/Roundtable/MenuItemActionHandler_Roundtable_Main.cpp
grep -qx "$f" cmake/openshc-sources.txt.local || echo "$f" >> cmake/openshc-sources.txt.local
python tools/reimplementation-helper/batch/enable_local_functions.py | tail -1

X=src/OpenSHC/Rendering/ViewportRenderState/xyAreValid.cpp
A=src/OpenSHC/Synchrony/GameSynchronyState/isAIPlayer.cpp
sed -i 's/^    BOOLEnum ViewportRenderState::xyAreValid(/    inline BOOLEnum ViewportRenderState::xyAreValid(/' $X
sed -i 's/^    BOOLEnum GameSynchronyState::isAIPlayer(/    inline BOOLEnum GameSynchronyState::isAIPlayer(/' $A
grep -n "inline" $X $A

configure() {
  powershell -NoProfile -Command "Set-Location '$WTW'; \$env:PATH='$WTW\\MSVC1400-SP1\\VC\\bin;'+\$env:PATH; & cmake -DOPENSHC_FUNCTION_VISIBILITY_UNITS=$1 build-RelWithDebInfo *> tmp\\droptest-cfg.log; exit \$LASTEXITCODE"
}
configure ON
echo "== build C (manifest as committed, xyAreValid and isAIPlayer inline)"; date +%H:%M
python tools/reimplementation-helper/batch/build_parallel.py -j 3 2>&1 | tail -3
python tools/reimplementation-helper/batch/reccmp_report.py --run save "$OUTW\\on_inline.json" | tail -1
python tools/reimplementation-helper/batch/reccmp_report.py cmp "$OUTW\\on_with.json" > $OUT/cmp_inline.txt 2>&1
grep -i "worse\|better" $OUT/cmp_inline.txt | sort -u
grep -c . $OUT/cmp_inline.txt
grep "xyAreValid\|isAIPlayer" $OUT/cmp_inline.txt | sort -u

git checkout -- $X $A
cp tmp/sources.before-droptest2 cmake/openshc-sources.txt.local
python tools/reimplementation-helper/batch/enable_local_functions.py | tail -1
configure OFF
echo "== restored"; date +%H:%M; git status --short | grep -v "Globals/\|func.hpp\|^??" | head
