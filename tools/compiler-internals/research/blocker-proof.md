# What blocks the last functions from 100%, and can the original's translation units be read off the exe?

*Research branch `research/unit-map` (Krarilotus fork), worktree `S:\Projects\UCP\OpenSHC-design`, 2026-12-08.
Every number below is marked **[measured]** (a command in this file reproduces it), **[read]** (read from c2.dll
in Ghidra, or from status remarks) or **[inferred]** (my reasoning from measured facts, not tested itself).
Tools are in `tools/compiler-internals/` on the branch; data files are in `D:\Downloads\openshc-design\`.*

All tools share one environment line (Git Bash, from the worktree):

```
export PYTHONIOENCODING=utf-8 C2_PDB='D:\Downloads\openshc-design\symbols\c2.pdb'
python tools/compiler-internals/unit_image.py --rebuild --stats   # 25 s: disassembles the original once (capstone)
```

## Summary

| | verdict | the one-line reason |
|---|---|---|
| H1 units from the image | **partly proven** | 19 spans (1784 of 3280 game functions, 62% of the code bytes) are *proven* single units; the rest is bounded (at least 18 units) but not cut |
| H2 the map predicts the measurements | **proven for the three units built, with 3 measured exceptions** | the three proven units built as one wrapper each (no list, no `/GL`): 654 of 726 at 100% against 639 default and 646 hand-listed; 36 up / 3 down against default |
| H3 linker ICF | **proven** | 0 identical bodies among 3280 game COMDATs; one `ret` serves 4 classes' methods and 69 table slots; a second call target restores both "identical arm" functions' instruction counts |
| H4 symbol count is per unit | **partly proven** | three sensitive functions of one (minimal-map) unit merged in address order: shifts 1 and 52 make all three 1.0000; merging moves each window, so the offset has to be swept per unit |
| H5 PGO / hidden inputs | **proven for PGO, partly for the rest** | PGO cannot instrument a non-`/GL` object (LNK1264); per-function `/Oy-` leaves no trace except an unused ebp |
| H6 classification | **done** | 326 functions below 100%: 118 pending, 208 worked; per-class counts and bytes below |

## H1. The original translation units can be reconstructed from the image - partly proven

### Method

1. **Disassembly of the whole `.text`** (`unit_image.py`) **[measured]**: 4373 functions, found from the 3666 resolver
   addresses, call/jump targets, data pointers and padded gaps; they cover 95.7% of the bytes of `.text`, no
   function overlaps the next. The game's own objects end at the import thunks (0x57cf90); above them sit the
   static CRT, a VS2003 library and the grouped `.text$yc/$yd` dynamic initialisers (`Global::Init`, `Meta`).
   **3280 game functions** below 0x57cf90, 3180 of them with a resolver name; 90 of the 100 unnamed ones are
   `std::string` / `ofstream` instantiations (C++ EH frames) interleaved with `ResourceManager` code inside one span.

2. **What c2 records, read in Ghidra on `c2.dll` [read].** `MscRecordInterProcRegInfo` calls `MscCollectUsedRegs`
   (0x10ba2030) after each function's allocation and stores the result on the function record (+0x60) *whatever*
   the status - also for a function with `__asm` or an unknown callee. `MscCollectUsedRegs` ORs every register
   destination of every real instruction **and every call's kill set** (calls are tuples whose dsts
   `LoAddCallScratchRegs` filled in), skipping only recursive self-calls. So the written set of a callee
   includes all of eax/ecx/edx as soon as its tree calls anything outside its unit, an import or a pointer.
   `LoAddCallScratchRegs` (0x10c3f5f0) uses that set only if the callee symbol is defined in this module and has
   its record - i.e. compiled **earlier in the same translation unit**.

3. **Emission order, checked against the compiler [measured].** `CgBuildCallGraph` -> `CgIdentifyRecursion` ->
   `CgBottomUpOrder` (0x10b05bd0) [read]: the function list starts in source order and is swept repeatedly; each
   sweep emits, in source order, every function whose callees are all emitted already. `emit_order_probe.py`
   generates random acyclic translation units (5-14 functions, random calls, random source order), compiles them
   with `/O2 /Ob0` and compares the `/FA` order with that rule: **40 of 40 identical**
   (`python tools/compiler-internals/emit_order_probe.py 40`). With call cycles 7 of 12 agree (the recursion breaker
   picks the back edge differently from my model; cycles are rare in the game, 12 SCCs holding 117 functions).
   Consequence: inside a unit every callee is at a lower address than its caller.

4. **Per call site** (`unit_evidence.py`, 17490 direct call sites in game code) **[measured]**:
   * **KEPT** - after the call the caller reads eax, ecx or edx (as an operand, a `push`, or an argument the next
     callee reads) before anything writes it, and the callee's whole direct call tree, assumed to be unit-mates,
     does not write that register. **261 sites in 212 caller/callee pairs** (ecx 155, edx 124). Proof that
     caller, callee and the callee's tree were one unit with the callee emitted first.
   * **RELOAD** - the caller re-loads a register with the same constant/register right before and after a call
     whose callee (optimistically) leaves it alone. Calibrated on a synthetic unit: a known callee gets no reload
     (`mov ecx, OFFSET g` is emitted once), an unknown one gets it again. **139 sites, 79 pairs**; weaker, because
     the callee could have been `inline`-declared (no record) - but **no pair has both a KEPT and a RELOAD site**.
   * **ANOMALY** (a register read after a callee that writes it): 7 sites, all calls into hand-written CRT
     assembly (`_chkstk`, which preserves ecx) - none between two game functions.

5. **Combination** (`unit_map.py`) **[measured]**: overlapping KEPT spans (lowest member of the callee's tree up
   to the caller - units are contiguous) merge into **19 proven spans**; every upward call (2375 pairs, 4290
   sites, callee above caller outside a call cycle) and every downward RELOAD pair (48) must cross a boundary.

```
python tools/compiler-internals/unit_evidence.py --out D:/Downloads/openshc-design   # call_sites.tsv, pairs.tsv
python tools/compiler-internals/unit_map.py --out D:/Downloads/openshc-design -v      # unit-map.tsv, unit-spans.tsv, unit-bounds.tsv
python tools/compiler-internals/unit_map.py --strings
```

### Results

* **No contradiction between the evidence kinds [measured]**: inside the 19 proven spans there are 1907 downward
  call pairs, **0 upward calls and 0 RELOAD pairs**; all 261 KEPT sites have the callee below the caller.
* **Proven spans [measured]** (`unit-spans.tsv`), 1784 functions, 945 114 of 1 515 107 bytes (62%). Mixed classes
  in one unit are the rule: span 2 is `BuildingsState` + the free `Map::Buildings::Update*` functions; span 19
  `UnitsState` + `Map::Units::Update*`; span 9 `ResourceManager`, `GameCore`, `LowLevelMemory`,
  `WindowAndDirectDraw`, `FontSizeClass`, `TextManager`, `DecoderState`, `FilePackager` and the STL.

| span | range | fn | KEPT sites | classes |
|---|---|---|---|---|
| 2 | 0x409370-0x422c60 | 255 | 29 | BuildingsState 160, Map::Buildings 75 |
| 3 | 0x434340-0x447dc0 | 151 | 3 | UI::BuildingMenus 79, BuildingAndStatusMenu 18 |
| 9 | 0x46a850-0x479540 | 268 | 17 | STL 90, ResourceManager 33, GameCore 18, LowLevelMemory 15 |
| 10 | 0x47e5b0-0x490690 | 186 | 8 | Synchrony::Commands 113, GameSynchronyState 59 |
| 16 | 0x4f6c60-0x515a20 | 200 | 64 | TileMapState 175, WallAndPitchState 11 |
| 19 | 0x52f070-0x577cc0 | 281 | 76 | UnitsState 181, Map::Units 86 |
| 1, 4-8, 11-15, 17, 18 | | 13-67 each | 1-31 | see `unit-spans.tsv` |

* **Fewest units consistent with everything: 18 [measured]** (17 boundaries). Each boundary has a window of
  allowed positions (`unit-bounds.tsv`): only one is pinned to a single function (0x449c40, `SFXState`), the others
  can sit at 3-126 function starts. The 1496 functions outside proven spans are assigned by position only.
* **Against the Rich header [measured]**: 100 C++ objects. A minimal static `/MT` WinMain linked with the same
  toolchain carries 27 C++ (+72 C, 16 MASM) objects; one that uses `std::string`, `ofstream`, `sprintf`, `new`
  pulls 61 C++ (+148 C, 28 MASM). The game uses those (takeScreenshot writes an `ofstream`), so the game's own C++
  translation units number roughly **40-73** [inferred from the two probes]. The image-proven minimum of 18 is
  therefore a lower bound by a factor of 2-4: most boundaries leave no register trace.
* **String literals carry no boundary information [measured]**: 895 of 897 pooled literals are in `.rdata` in the
  address order of their first user, across unit boundaries too (objects keep link order), so their order
  repeats the function order and cuts nothing. Per-object `.data` chunks were not analysed.
* **Contradictions with the hand lists [measured]** (`unit_predict.py`): of the 353 `function-visibility.txt` entries
  91 are KEPT pairs, 224 lie inside one proven span, and **23 join functions the image puts in different units**
  (13 x `Update*` -> `getBuildingResourceAmountByUid` 0x409330, 6 x `-> xyAreValid` 0x401000, 4 x `-> isAIPlayer`);
  three of them even show a RELOAD of ecx around that very call. Of the 1083 direct calls between two
  `compiler-flags-gl.txt` files, 195 are KEPT, 670 same span, 180 undecided and **38 forbidden** (callee above the
  caller, or RELOAD) - these include every documented `/GL` regression: `checkBuildingCanBePlacedHere` and
  `setConstructionGFXLayer...` -> `convertCommandBuildingTypeToBuildingType` (RELOAD at 5 sites),
  `lightUpBuilding` / `updateGateDrawBridgeOpenCloseLogic` -> `getBuildingSizeIndexMappingData` (callee above),
  `canUnitReachBuildingPerimeter` -> `selectionContainsOnlyArabAssassins`, the five workshops ->
  `updateBuildingPlacementRotationPreview`. (`visibility-needed.tsv`, `visibility-forbidden.tsv`.)

**Verdict H1: partly proven.** Where the original kept a volatile register across a call, the unit is proven and
the evidence is internally consistent. The map is complete for 62% of the code; for the rest only a lower bound
(18 units against an estimated 40-73) and boundary windows exist. More reimplemented callers do not tighten it -
the evidence comes from the original's code, not from our sources - so the remaining boundaries need a different
signal (`.data` chunk order, or measurement).

## H2. The unit map predicts the measurements we already have - proven for the three units built, with 3 measured exceptions

### Against existing numbers [measured, `unit_predict.py`, `D:\Downloads\openshc-design\work\pairs_check.py`]

* `tu_merge.py --batch` pairs that reached 1.0 by keeping `this` in ecx: **every one is a KEPT pair** in the image
  (`processSyncPacket`, `updateMoatCountdownTimers`, `updateNeededEmployeeCount`, `buildingIsAccessible`,
  `canUnitReachBuildingPerimeter`, `encodeData`/`decodeData`/`swapMapDataWithNextMap` -> `copyData`, plus
  `getSalesPrice`, `determineGameTicksToPerform`, `destroyBuildingAndLinkedDuplicates`, `lightUpBuilding` ->
  `getBuildingFlammabilityFactor`).
* Every pair measured **worse** when merged is excluded by the image: `addBuildingToTargetableBuildings` and
  `selectionContainsOnlyArabAssassins` sit above their callers; `getFireEntityIDAtTile` (0x401540) lies below the
  whole window of the first boundary (0x407190-0x40c5f0), so in another unit for every allowed cut;
  `convertCommandBuildingTypeToBuildingType` is RELOADed around 5 of `checkBuildingCanBePlacedHere`'s 8 calls.
* `resolveBuildingEntryAccessibility` (100 -> 31.2 with units ON) has a KEPT edx across
  `getBuildingHeightForBuildingID` in span 2: it needs that callee; units ON moved the callee into a wrapper and off
  the `/GL` list, so it lost sight of it [inferred from the two facts].
* 29 status lines on main name a visibility dependency; **19 have a KEPT site**. The 10 without are the five
  `TileMapState` brushes (`setLand`, `useEraserBrush`, `createPlateau`, `useLevelBrush`, `isValidCastleSiteLocation`,
  plus `useTerrainHeightBrush`) -> `getTileForBrush`, `IgniteFireAtMiniTile`, `readFirst/NextPartOf...` ->
  `putFileNameAndAppendFileExtension`, `UpdateSlave`. Likewise the workshop pairs `-> updateVisuallyActiveState`
  and `UpdateStables -> validateBuildingTetheredUnits` (0.35 -> 0.995 merged) show no KEPT site: the callee
  writes eax, ecx and edx itself, and the caller overwrites cx right after the call. **The register evidence is
  sufficient for "same unit", not necessary**: something else that comes with a unit-mate moves these functions.
  The unit build below confirms it for the brushes: they reach 100 inside their proven unit. Candidates
  for the mechanism: the TU symbol count (pasting a callee adds declarations, H4) - not separated.

### The decisive build - measured

Three builds of **exactly the same 726 files** - every main source of proven spans 2 (`BuildingsState` +
`Map::Buildings`, 252 files), 16 (`TileMapState`, 200) and 19 (`UnitsState` + `Map::Units`, 274) - with the
resolver flag on for each of them that main records at 100% (672 functions) and nothing else in the build list.
Functions of other units are called through the original binary in all three builds, so main's number (full tree)
and these numbers differ; the three builds compare with each other.

| build | how | at 100% | normalized 100% | mean | bytes still differing |
|---|---|---|---|---|---|
| (i) default | single files, `cmake/compiler-flags-gl.txt` applies | 639 | 646 | 97.87 | 27 476 |
| (ii) hand-listed | (i) with `-DOPENSHC_FUNCTION_VISIBILITY_UNITS=ON` (`function-visibility.txt`) | 646 | 654 | 97.86 | 23 990 |
| **(iii) unit map** | **one wrapper TU per proven span, members in address order, no `/GL`, no list** | **654** | **662** | **98.69** | **17 471** |

Against (i): (ii) is 32 higher / 13 lower, (iii) is **36 higher / 3 lower**. Against (ii): (iii) is 18 higher /
3 lower. Per function (`unit-build.tsv` lists every member whose number differs between the builds):

| function | main | (i) default | (ii) hand | (iii) units |
|---|---|---|---|---|
| `setLand` / `useLevelBrush` / `isValidCastleSiteLocation` / `createPlateau` / `useEraserBrush` | 100 | 29.9 / 53.0 / 61.6 / 83.9 / 95.0 | 100 | **100** |
| `UpdateHunter`, `UpdatePitchman`, `UpdateAppleFarmer`, `UpdateDairyFarmer`, `UpdateTunneler`, `UpdateArabianArcher`, `UpdateAssassin` | 93.9-100 | 93.9-97.0 | 100 | **100** |
| `UpdateBlacksmith` / `UpdateArmorer` / `UpdateTanner` / `UpdateWoodcutter` / `UpdateBaker` | 92.9-95.6 | 89.5-94.4 | 96.7-98.3 | same as (ii) |
| `processUnitAttackOtherUnit`, `canUnitReachBuildingPerimeter` | 100 | 64.0, 60.1 | 100 | **100** |
| `updateBuildingAreaTileGraphics`, `UpdateDrawBridge`, `updateGateDrawBridgeOpenCloseLogic` | 100 | 38.5, 33.3, 46.9 | 38.5, 33.3, 47.7 | **100** |
| `resolveBuildingEntryAccessibility`, `determineBuildingEntranceFromKeepArea`, `computeBuildingEntranceFlagsForOrientations` | 100 | 100 | **31.2, 31.2, 30.7** | 100 |
| `UpdateTannersWorkshop`, `UpdateBrewery`, `UpdateMill`, `UpdateGranary`, `UpdateArmory` | 54.9-90.4 | 81.2, 78.1, 90.4, 60.9, 54.6 | **22.6, 29.5, 36.8, 33.6, 45.4** | as (i) |
| `UpdateTower2` / `UpdateTower4` | 97.5 / 82.4 | 97.5 / 82.4 | 97.5 / 82.4 | **99.4 / 99.0** |
| `checkBuildingCanBePlacedHere` | 97.3 (ON, full tree) | 40.1 | 61.7 | 61.7 |
| `renderPreviewMapperWithBrush` | 100 | 100 | 100 | **79.3** |
| `recomputeUnitStandingHeight` | 100 | 100 | 100 | **98.8** |
| `UpdateFletcher` / `acquireShootTarget` | 73.6 / 71.7 | 91.5 / 78.7 | 88.5 / 80.5 | 88.5 / 78.7 |

What it shows [measured unless marked]:

* **The unit map reproduces every hand-found gain in these units without a list, and avoids every hand-list
  regression.** In span 2 the hand list puts `BuildingsState` members into wrappers that take them out of the `/GL`
  pairs they needed (`resolveBuildingEntryAccessibility` 100 -> 31.2, the case recorded on main, reproduced here)
  and gives the workshops sight of callees of another unit; the unit wrapper has neither problem.
* The image-flagged negatives recover only in (iii): `updateGateDrawBridgeOpenCloseLogic` and friends see
  `getBuildingSizeIndexMappingData` (span 16) through `/GL` in (i) and (ii), and are 100 when they do not.
* **The five brushes reach 100 although the image shows no kept register at their calls** (`-> getTileForBrush`,
  which writes eax, ecx and edx): being in the right unit matters beyond the kill set. Which c2 effect that is was
  not isolated (candidates: the TU symbol count - H4 - or another same-module record).
* **Three exceptions**: `renderPreviewMapperWithBrush` (100 -> 79.3), `recomputeUnitStandingHeight` (100 -> 98.8) and
  `UpdateFletcher` (91.5 -> 88.5, as with the hand list). In the first, the wrapper tells the caller that
  `getCastleBuildRangeForMapSize` (a span-16 unit-mate, itself at 100%, writes only eax and ecx) leaves edx alone, and
  our allocation changes from the first instruction; the original did not use that knowledge. Either that callee
  was `inline`-declared in the original (same unit, no register record - `gl-conundrum.md` section 2), or the proven
  span is not one unit after all. [inferred; the first is consistent with every other measurement, the second would
  contradict the contiguity of objects]. A unit build therefore needs a per-callee opt-out ("this unit-mate was
  inline"), and the image cannot say which callee needs it.
* `checkBuildingCanBePlacedHere` stays at 61.7 in (ii) and (iii): main's 97.3 was measured with the whole tree ON,
  i.e. with unit-mates outside these three units; not resolved here.
* `UpdateLord`, `UpdateCow`, `UpdateSiegeTower`, `UpdateMaceman`, for which the image names unit-mates no list grants,
  exist only on fork branches and were not part of the experiment.

Commands. (iii) compiles and links in about 5 minutes; (i) and (ii) took over an hour each on the loaded machine,
almost all of it the LTCG link of the `/GL` members:

```
python tools/compiler-internals/unit_build.py apply single --by-span --units 2,16,19      # (i)
python tools/reimplementation-helper/batch/build_parallel.py -j 3
python tools/compiler-internals/unit_build.py snap D:/Downloads/openshc-design/snap_single.json
# (ii): the same apply, then OPENSHC_FUNCTION_VISIBILITY_UNITS:BOOL=ON in build-RelWithDebInfo/CMakeCache.txt, build, snap_visibility.json
python tools/compiler-internals/unit_build.py apply proven --units 2,16,19                 # (iii), cache OFF; build, snap_proven.json
python tools/compiler-internals/unit_build.py table default=D:/Downloads/openshc-design/snap_single.json \
    handvis=D:/Downloads/openshc-design/snap_visibility.json proven=D:/Downloads/openshc-design/snap_proven.json \
    --by-span --units 2,16,19 --changed --ignore-main --tsv D:/Downloads/openshc-design/unit-build.tsv
```

Trap met on the way: an LTCG link killed mid-write leaves a truncated `OpenSHC.dll` (exactly 2 MiB) that nmake then
treats as up to date; reccmp fails with "Unknown file format". Delete the DLL, PDB and ILK and link again.

## H3. Linker identical-COMDAT folding (`/OPT:ICF`) - proven

`python tools/compiler-internals/icf_probe.py -v` and `python tools/compiler-internals/icf_arms.py`

* **Identical bodies [measured]**: among the 3280 game functions (COMDATs under `/Gy`), compared position-
  independently (call targets absolute, jump tables relative), **0 bodies occur twice**. In the library/CRT part,
  19 bodies occur 142 times (75 x `ret` among the `.text$yd` terminators, CRT asm thunks): those are not COMDATs, so
  the linker could not fold them - which is the contrast that shows folding ran where it could.
* **Trivial bodies [measured]**: all 51 distinct bodies of at most three instructions (`ret`, `ret 4`, `ret 8`,
  `xor eax, eax; ret`, `mov eax, 1; ret`, `or eax, -1; ret`, ...) exist at **exactly one address** each.
* **One address, several source functions [measured]**: `DoNothing` (0x469f10, `ret`) is called with
  `mov ecx, imm` set right before the call on four different global objects (0x1a93208, 0x1387f38, 0xf2cc38,
  0x23fc8e8 - four classes) and stored at 69 places in callback tables: several classes' empty methods and
  callbacks folded into one.
* **The two identical-arm functions [measured, `icf_arms.py`]**: the source from the fork branch compiled with
  `quick_diff`, once as is and once with the second arm calling a different function of the same signature:

| function | as is | second call target | original |
|---|---|---|---|
| `updateTribes` (tribe types 17/18 -> `markTribeAsAnimalTribe`) | 89 instr., 0.9670 | **93 instr.**, 0.9892 | 93 |
| `MenuView_BuildingAndStatusMenu_DoEveryFrame` (barracks / mercenary post -> 0x43a8d0) | 268 instr., 0.9907 | **270 instr.**, 0.9945 | 271 |

  With one target `FgDoCommonTailMerge` folds the two identical arms after allocation; with two targets it cannot,
  and the arm count is the original's. (The twin must not be called by another arm of the same switch, or the
  twin arm merges with that arm instead - the first attempt did exactly that.) The rest of each gap is unrelated.
* **Our DLL never folds [measured]**: `CMAKE_SHARED_LINKER_FLAGS_RELWITHDEBINFO = /debug /INCREMENTAL:YES` -
  incremental linking implies no ICF, so two source functions stay two addresses.

**What the resolver/reccmp side needs [inferred]:** two source functions (two `// FUNCTION:` markers, two resolver
entries, two symbols) for one original address. reccmp matches one recompiled symbol per original address, so the
second needs an alias annotation (e.g. `// FUNCTION: STRONGHOLDCRUSADER 0x0043A8D0 (folded)`) that reccmp skips
when comparing but the resolver generator accepts, and `MACRO_FUNCTION_RESOLVER` has to allow two names with one
`Address::` constant. Which source names belong to the folded address is not in the image; per call site it is a
reverse-engineering decision (here: mercenary post vs barracks, tribe 17 vs 18).

## H4. "Matches only at some TU symbol counts" is unit numbering - partly proven

**The mechanism [read, from msvc-backend.md and c2.dll].** `shift_sweep.py` prepends N `typedef short` lines; each
adds one to the front end's symbol counter for everything declared after it. `GrgImmedTupleHash` (0x10b5c050) files
address constants in the 64-bucket `_ImmedHashTable` by `symbol number & 0x3f`; `CreateGlobregs` (0x10b5abe0) frees
worthless immediate candidates bucket by bucket and `GrgNewGlobreg` (0x10b5b7b0) reuses the freed candidate
numbers last-in-first-out. Greedy passes that walk candidates in number order (`FoldTooCheapDefs`, `SpillObvious`)
then decide differently. Only `& 0x3f` reaches the allocator, hence the period of 64.

**Collected [measured from status remarks, `blocker_classes.py`]**: 12 functions name the symbol count;
of them 5 reach or nearly reach 100 at some shift (`isOpponentBuildingInRange` 1.0 at 24 and 37,
`LaunchSinglePlayerGameUnk`, `UpdateUnitLossSpeechFeedback`, `ShareGameSeed...` "100% until a header sync",
`createAnimal` best 0.965), and 7 are recorded with a flat sweep (no shift helps). Together with msvc-backend.md's
screen (`placeDefensiveStructureTile`, both sliders, `MenuItemActionHandler_UnusedChooseAvailableKeeps_Main`,
`DisplayMapDescriptionAndAllocatePlayersToSlots`, `UpdateFireBallistaBuilding`).

**The per-unit test [measured]** (`unit_shift.py`). The only unit with several known shift-sensitive functions is
minimal-map unit 9 (0x4916c0-0x4a9eb0, not a proven span): `MenuItemRenderFunction_GameplayOptions_SpeedSlider`
(0x492080), `MenuItemRenderFunction_SoundOptions_VolumeSlider` (0x4929c0) and `isOpponentBuildingInRange`
(0x4a9200, from `fork/improve-r2/navigation-b`). Each was swept over 0-63 alone, and all three merged into one
file in address order:

| function | alone: best | shifts at best | merged: best | shifts at best |
|---|---|---|---|---|
| SpeedSlider | 1.0000 | 0-3, 46-62 | 1.0000 | 0-3, 46-62 |
| VolumeSlider | 1.0000 (0.9545 at shift 0) | 42-58, 60-63 | 1.0000 (1.0000 at 0) | 0-3, 46-62 |
| isOpponentBuildingInRange | 1.0000 (0.9939 at 0) | 24, 37 | 1.0000 | **1, 52** |

**Shifts 1 and 52 give all three 1.0000 at once in the merged unit.**

```
python tools/compiler-internals/unit_shift.py D:/Downloads/openshc-design/work/shift_unit9 \
  src/OpenSHC/UI/MenuItems/GameplayOptions/MenuItemRenderFunction_GameplayOptions_SpeedSlider.cpp \
  src/OpenSHC/UI/MenuItems/SoundOptions/MenuItemRenderFunction_SoundOptions_VolumeSlider.cpp \
  fork/improve-r2/navigation-b:src/OpenSHC/Map/Navigation/PathFindingState/isOpponentBuildingInRange.cpp -j 2
```

**Verdict H4: partly proven.** One offset per unit was enough for the one unit tested, and in a unit build the
offset belongs to the unit: a later member sees all earlier members' declarations, so the windows move when the
members are merged and single-file sweeps do not predict it (24/37 alone became 1/52). It is a stand-in, not a
reconstruction: the original's headers are unknown, our numbering differs, and a padding only aligns
`symbol number & 0x3f` for symbols declared after it. Not shown: that it holds for a proven span with more sensitive
members (none of the proven spans holds two known ones; screening all 726 members at four shifts, about 2900
compiles, was not run). 7 of the 12 functions whose remarks name the symbol count are flat over all 64 shifts
according to those remarks: for them the symbol count is not the blocker.

## H5. PGO and other inputs that leave no trace - PGO proven absent, the rest partly readable

* **PGO needs `/GL` objects [measured]** (`D:\Downloads\openshc-design\work\pgo\`): a plain `cl /O2` object linked
  with `/LTCG:PGINSTRUMENT` fails with *LNK1264: /LTCG:PGINSTRUMENT specified but no code generation required;
  instrumentation failed*; the same source compiled with `/GL` instruments (it writes a `.pgd`). `/LTCG:PGOPTIMIZE`
  without a `.pgd` fails with LNK1266. The Rich header shows 0 of 270 C/C++ objects with `/GL` (ids 0x71/0x72), so no
  function of the original went through instrumentation or profile-guided optimisation, and every c2 path gated on
  `_PogoFlag != 0` (no tail merge, the `Spillcosts` count-free penalty, `PogoOptCodeMotion`,
  `PogoCreateFinalOrder`) is ruled out as an explanation. **Proven.**
* **Per-file/per-function settings, what the image shows** (`python tools/compiler-internals/flags_probe.py`) **[measured]**:

| input | trace in the image | census over the 3280 game functions |
|---|---|---|
| `/O2` vs `/O1` | `/O1` idioms (`xor r,r; inc r`, `push imm; pop r`), 16-byte function alignment, loop padding | 0 `/O1` idioms (library: 41 and 79), 100% 16-aligned (library 54%), 992 loop-alignment fillers: all game code is `/O2`-class |
| `/Od`, `/Oy-` file-wide | ebp frame + `this` stored to the frame | 56 frames: 46 hand-written `__asm` (35 by `mov/cmp reg, 0` or string/rotate instructions, 11 whose matching reimplementation is an `__asm` macro), 7 aligned locals (`and esp, -8`), 3 C++ EH; **0 unexplained, 0 `this`-to-frame** |
| per-function `#pragma optimize("y", off)` / `/Oy-` | **none** when the function needs no stack slot: tested, `three_noy` is byte-identical to `three`; a frame appears only once something spills (`four_noy`). The only trace is that ebp is never used | 256 frameless functions save ebx/esi/edi and never touch ebp; 29 of them store to a stack slot - those are the candidates where an available ebp would usually have been used. `UpdateJuggler` (0x549090) is one; its 100% on `improve-r2/units-update` uses exactly that pragma |
| `/Ob` level | a same-unit callee small enough to inline that is called | KEPT callees of 2-6 instructions are called (`returnFalseStub`, `getBuildingStorageTypeForResourceType`, `SetTribesPatrolButtonPressed`): consistent with `/Ob1` (only `inline`-declared) or `__declspec(noinline)`, not with `/Ob2` - our build uses `/O2` = `/Ob2`, and a probe with `/Ob1` called them where `/O2` inlined [measured on a synthetic unit; for the game this is inferred] |
| `/GS` | `__security_check_cookie` epilogue | 129 functions |
| `/arch:SSE*` | xmm registers | 0 (x87 in 32 functions) |
| `/QIfist`, inline float->int | `fistp` instead of `_ftol2` | 41 `_ftol2` calls, 0 `fistp` |
| `/Oi` | inline `rep movs/stos` | 47 / 20 |
| `/GF` | literals shared by several functions | 122 of 998 |
| `__declspec(noinline)`, `register`, `#pragma optimize("t"/"s")` per function | none beyond the code itself | not decidable from the image |

**`/Ob` needs a remark [inferred]**: if the original was built with `/Ob1`, every place where our `/O2` (`/Ob2`)
build inlines a small same-unit callee that the original calls would show as a missing call. The KEPT census
(68 KEPT call sites go to callees of at most 9 instructions, called, not inlined) supports `/Ob1` or `noinline`, but I did not
test a game function with `/Ob1`; this is the cheapest open experiment of H5. It does not hurt today's matching:
our sources call through the resolver's member-function-pointer constant (`MACRO_CALL` -> `Resolver::get()`), which
becomes a direct call only after the inliner has decided, so our `/O2` builds do not inline these callees either -
same-unit `Update*` functions match 100% with 5-instruction callees called [inferred from those matches]. It would
matter for a build that calls directly.

## H6. Classification of everything still below 100%

Sources: `origin/main` and the ten `fork/improve-r2/*` branches, highest percentage per address, 3665 resolver
addresses: 3339 at 100%, **326 below**. 118 of them are `0.0% | Pending` (no reimplementation). The 208 worked ones
were classified **by hand from their remarks** by the blocker that is *left* (the first mechanism a remark names is
often already fixed); 13 of them also need callee visibility for the number recorded. Bytes are the original
function sizes; "differing" is size x (1 - match).
`python tools/compiler-internals/blocker_classes.py -v` -> `blockers.tsv`

| class | count | bytes | mean % | bytes differing | resolved by |
|---|---|---|---|---|---|
| pending (no source) | 118 | 50 684 | 0 | 50 684 | - |
| unit / callee visibility | 19 | 53 239 | 90.4 | 5 289 | **H1 unit build** |
| identical arm / ICF | 2 | 1 984 | 82.1 | 465 | **H3** (second symbol) |
| TU symbol count | 5 | 5 985 | 97.3 | 122 | **H4** (per-unit padding), if H4 holds |
| draft / structural rewrite needed | 17 | 104 020 | 62.2 | 38 488 | source work |
| tail merge / block layout | 25 | 38 614 | 81.0 | 6 616 | none of H1-H5 (some may move with H1, see below) |
| stack slot order | 9 | 15 694 | 90.9 | 1 538 | none |
| scratch-register rotation (eax/ecx/edx) | 22 | 26 808 | 90.7 | 1 784 | none (H1 for 1-2) |
| which value gets a callee-saved register | 62 | 91 360 | 78.9 | 20 987 | none directly; H1 for the 6 with KEPT evidence |
| instruction scheduling / operand order | 33 | 30 816 | 96.3 | 1 045 | none (H4 for some) |
| real structural difference | 12 | 21 204 | 74.8 | 5 864 | source work |
| no remark | 2 | 3 490 | 86.3 | 274 | - |
| **total** | **326** | **443 898** | | **133 154** | |

**What H1 adds to this table [measured]**: 30 of the 208 worked functions have KEPT evidence, i.e. the image
names the unit-mate they need: 14 in the visibility class, but also 6 "callee-saved register", 4 "draft",
3 "scheduling", 1 each "stack slot", "structural", "rotation" - for those the allocation differences may be the
symptom of a missing unit-mate rather than a tie in c2. Not granted by either hand list today: `UpdateLord` ->
`makeUnitStopWalking...`, `checkIfCitizenUnitIsAlive...`; `UpdateCow` -> `makeUnitStopWalking...`, `sitDownIfStanding`;
`UpdateSiegeTower` -> `deselectUnit`; `aiRecruitUnits` -> `getCurrentDesiredAttackRaidUnitCount`;
`executeDefaultCastleAIV` -> `findAppropriateGridLocationForBuilding`; `renderMap` -> `resetBatchedRender`;
`takeScreenshot` -> `fillMemory_ByteValue`; three `TextEditor` handlers -> `helpToken_*`, `get*HelpColorEntryIndex`;
`updateNofFpoints` -> `floodFillCasDisFromSignpost`. 20 functions RELOAD a register around a call (the original did
*not* know that callee); for 5 of them (`checkBuildingCanBePlacedHere`, `setConstructionGFX...`, `UpdateWoodcutter`,
`UpdateBrewer`, `UpdateArmorer`) a hand list grants it anyway.

## What follows for the build

Each fact with its status:

1. **Build units, not lists [measured].** For the 726 files of three proven units, one wrapper translation unit per
   unit (members in address order, no `/GL`, no `function-visibility.txt`) gives 654 functions at 100%, against 646
   with the hand list and 639 in the default build, and removes 36% of the bytes the default build still gets wrong
   (27 476 -> 17 471). The hand list's regressions (`resolveBuildingEntryAccessibility` 31.2, workshops 22-37) do not
   occur. For these units, unit membership replaces both the `/GL` list and the visibility list.
2. **How many units, how sure [measured].** 19 spans are proven single units (1784 functions, 62% of the game's code
   bytes, no contradicting site). The whole image needs at least 18 units; the original had roughly 40-73 C++ game
   objects [inferred: Rich header minus the CRT/STL objects of two probe links]. Outside the proven spans,
   membership is only bounded: 17 boundaries, each with a window of 1-126 possible positions (`unit-bounds.tsv`).
   The image will not decide those; each candidate cut needs a measured wrapper build.
3. **A unit build needs two escape hatches.** (a) [measured, cause inferred] a unit-mate the original did not know
   although it sits in the unit (`renderPreviewMapperWithBrush` -> `getCastleBuildRangeForMapSize`, most likely an
   `inline` function in the original): a per-call "no register record" switch, in our sources e.g. calling that one
   callee through the resolver with its flag off; 3 of 726 members needed it here. (b) [measured] two source
   functions for one folded address (H3).
4. **The hand lists contradict the image [measured]**: 23 `function-visibility.txt` entries and 38 `/GL` call pairs
   join functions the original did not compile together (`visibility-forbidden.tsv`); 4 KEPT pairs are granted by
   neither list, and their callers are already at 100%.
5. **ICF [measured]**: the original's linker folded identical functions; `updateTribes` and
   `MenuView_BuildingAndStatusMenu_DoEveryFrame` get their missing arm back with a second call target (89 -> 93 of 93,
   268 -> 270 of 271 instructions). It needs a resolver/reccmp convention for two names at one address.
6. **Symbol count [measured on one unit]**: in a unit build one padding per unit reproduced all three sensitive
   members. Sweep it per unit once the member list is final (64 compiles per sensitive member).
7. **Not explained by register knowledge [measured]**: the right unit lifts functions that keep no register across
   the call (the five brushes 29.9-95.0 -> 100; the workshop pairs in `tu_merge`). The mechanism was not isolated,
   so the KEPT evidence finds units but cannot say which members need them.
8. **What H1-H5 resolve in the H6 table [inferred from the per-class lists]**: the unit/visibility class (19 functions,
   5 289 differing bytes) and the 30 functions of any class whose KEPT evidence names a unit-mate; ICF (2); symbol
   count (5, by per-unit padding). Not addressed by a unit layout: 62 "which value gets a callee-saved register",
   33 scheduling/operand order, 25 tail merge/layout, 22 scratch rotation, 9 slot order, 17 drafts and 12 structural
   differences (76 322 differing bytes together), plus 118 functions (50 684 bytes) not written yet. Build (iii)
   shows that part of those classes moves anyway once the unit is right (`UpdateTower4` 82.4 -> 99.0, which no remark
   had put in the visibility class).
9. **Hidden compiler inputs [measured]**: no PGO; all game code is `/O2`-class; no `/Od` and no file-wide `/Oy-`
   function. A per-function `/Oy-` is invisible except as an unused ebp (29 candidates; `UpdateJuggler` matches 100
   with the pragma). `/Ob1` against `/Ob2` is open and matters only for direct calls.
10. **Cost [measured]**: the unit build of three large units compiled and linked in about five minutes; the default
   and hand-listed builds of the same files each needed over an hour here, nearly all of it the LTCG link that the
   `/GL` members force. Unit wrappers need no `/GL` at all.
