# Reproducing the translation-unit design

Everything is computed from `_original/Stronghold Crusader.exe`, the `*.func.hpp` resolvers and
`cmake/function-visibility.txt`. No Ghidra and no build are needed for steps 1-3. Python needs `capstone`
(`pip install capstone`, or use the reccmp venv's python).

## 1. Evidence from the image (tools on branch `research/unit-map`, commit 536823dba)

```
python tools/compiler-internals/unit_image.py --rebuild --stats      # disassembles the original once (about 25 s)
python tools/compiler-internals/unit_evidence.py --out DATA_DIR      # call_sites.tsv, pairs.tsv
python tools/compiler-internals/unit_map.py --out DATA_DIR -v        # unit-map.tsv, unit-spans.tsv, unit-bounds.tsv
```

Checked on 2026-12-08 in a clean checkout of 536823dba: all five files come out byte-identical to the copies in
`unit-data/`.

## 2. The design (this branch)

```
python tools/compiler-internals/unit_design.py DATA_DIR
```

reads `DATA_DIR/unit-map.tsv` and `DATA_DIR/pairs.tsv` (step 1, or `unit-data/`) and the manifest and resolvers of
`origin/main`, and writes `DATA_DIR/unit-design.tsv` and `DATA_DIR/unit-design-functions.tsv`. Those two are committed
as `cmake/translation-units-proposed.tsv` and `cmake/translation-units-functions.tsv` (byte-identical on a re-run).
The header functions are the `HEADER` set at the top of the script; the 18 "probable" unit starts come from the
class-population heuristic in the script and are not evidence.

## 3. Inlined copies of the header functions

```
python tools/compiler-internals/inline_scan.py scan tools/compiler-internals/inline_probe/inline_targets.json out.json
python tools/compiler-internals/inline_scan.py show 00401000 54
```

## 4. Compiler probes

`inline_probe/README.md` has the four `cl` command lines and what each listing shows.

## 5. The drop test

`droptest/droptest.sh` and `droptest/droptest2.sh` are the scripts as they ran, with the paths of the machine they
ran on (a worktree of `improve-r2/units-update` with the data resolvers on). They build with
`-DOPENSHC_FUNCTION_VISIBILITY_UNITS=ON` and compare `reccmp_report.py` snapshots; the comparisons are
`droptest/without-entries-vs-committed.txt` and `droptest/inline-vs-committed.txt` (A -> B and A -> C, one line per
function). They need the original exe, the toolchain and about ten minutes per build.
