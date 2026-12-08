# The translation units the original probably had

*Design draft, 2026-12-08. Input: `cmake/function-visibility.txt` on main (1291076e8) and the image evidence from
branch `research/unit-map` (`unit_image.py`, `unit_evidence.py`, `unit_map.py`). Data:
`cmake/translation-units-proposed.tsv` (one row per unit) and `cmake/translation-units-functions.tsv` (every game
function with its unit). Script: `tools/compiler-internals/unit_design.py`.*

Every statement is marked **[measured]** (computed from the image or the manifest), **[inferred]** (follows from
measured facts under a stated assumption) or **[guess]**.

## What the design rests on

1. **A unit is one contiguous address range** [inferred: the linker places an object's functions together, in object
   order], and inside a unit every callee lies below its caller (`c2` emits a unit bottom-up) [measured on synthetic
   units, 40 of 40, on `research/unit-map`].
2. **Same-unit proof**: the original keeps eax/ecx/edx alive across a call. 261 call sites in 212 caller/callee pairs
   do [measured]. Overlapping proofs merge into **19 proven spans** holding 1,784 of the 3,280 game functions.
3. **Different-unit proof**: an upward call (callee above its caller, outside a call cycle), or a register reloaded
   around a call whose callee leaves it alone. Every such pair needs a unit start between its two ends. The fewest
   starts that satisfy all of them is 17, so the original had **at least 18 units** [measured].
4. **The manifest** adds what the image cannot show: a pair that only matches when the caller sees the callee.

## What `function-visibility.txt` says, checked against the image

353 caller → callee lines, 340 resolved to addresses [measured]:

| | entries | meaning |
|---|---:|---|
| register kept across this call in the original | 91 | proven unit-mates |
| callee below caller, no register trace | 216 | consistent; evidence is our reccmp measurement only |
| no direct call from caller to callee in the image | 30 | the callee is a callee's callee: listed because a callee's kill set includes its own callees' (e.g. `UpdateWoodcutter` → `setupUnitSharingTileIDs`) |
| register **reloaded** around this call in the original | 3 | the original did not know the callee (`UpdateWoodcutter`, `UpdateBrewer`, `UpdateArmorer` → `getBuildingResourceAmountByUid`) |

Taken as "must share a unit", the manifest's 340 entries merge **the whole image into one unit** [measured], because
three small callees near the start of the image are listed from the units code half a megabyte further up:

| callee | address | listed from | entries |
|---|---|---|---:|
| `getBuildingResourceAmountByUid` | 0x00409330 | 12 `Map::Units::Update*` (0x540EC0–0x564250) | 12 |
| `xyAreValid` | 0x00401000 | 6 `Map::Units::Update*` | 6 |
| `isAIPlayer` | 0x004010B0 | 3 `Map::Units::Update*`, `MenuItemActionHandler_Roundtable_Main` | 4 |

Without those 22 entries the other **318 fit inside one design unit each**, and none of them crosses a forced
boundary [measured].

What the three are [inferred]: the image *starts* with five tiny functions of four different classes —
`ViewportRenderState::xyAreValid` (54 bytes), `ViewportRenderState::translateXYToTile` (21),
`TileMapState::processEntityDamageToBuildingCollateralThunk` (40), `GameStateStructures::isSameTeam` (32),
`GameSynchronyState::isAIPlayer` (36) — and only then the `EntityState` code. That is what member functions defined
in a class header look like: every object that uses one emits it, and the linker keeps the copy of the first object.
No caller anywhere keeps a register across `xyAreValid` (21 callers) or `isAIPlayer` (14 callers) [measured], which
fits `gl-conundrum.md` section 2, consequence 3: a header body gives the compiler no register record. So these
entries are not unit-mate evidence, and what they gain in our build has another cause — most likely that with
visibility units ON all listed `Update*` functions and helpers land in one wrapper and see each other
[guess; worth one measurement: drop the 22 entries, rebuild with units ON, compare].

## The design: 35 units

`cmake/translation-units-proposed.tsv`. A unit start is **forced** when the image demands a boundary there (18
units), **probable** when the class population changes for good at a place where a boundary is allowed (17 more)
[the second kind is a heuristic, see Caveats]. "Proven span" = the part of the unit the register evidence covers.

| # | range | fn | start | proven span | manifest entries | content, and a name for it |
|---:|---|---:|---|---|---:|---|
| 1 | 401000–409300 | 99 | forced | 1 | 1 | **Entities**: EntityState 47, Map::Entities 32, BinkControlClass 8; the five header inlines sit at its start |
| 2 | 409330–424310 | 264 | forced | 2 | 26 | **Buildings**: BuildingsState 165, Map::Buildings `Update*` 79 |
| 3 | 424320–4246B0 | 15 | probable | – | 0 | TextManager 15 (small accessors) |
| 4 | 4246E0–449B30 | 314 | probable | 3 | 1 | **UI building menus and menu views**: BuildingMenus 79, MenuItems, MenuViews, Helpers |
| 5 | 449C40–44C740 | 38 | forced | 4 | 0 | **SFX**: SFXState 26, Audio::SFX 5 |
| 6 | 44C7E0–455C60 | 59 | probable | 5 | 4 | **TextureRenderCore** 54 |
| 7 | 455D40–4572A0 | 20 | probable | – | 0 | GameStateStructures 20 |
| 8 | 4574C0–45CD10 | 83 | forced | 6 | 2 | **GameStateStructures** 80 |
| 9 | 45D060–45D9E0 | 18 | probable | – | 0 | TextEditorState 16 |
| 10 | 45DA20–462FF0 | 33 | forced | 7 | 0 | **TextEditor**: TextEditorState 25, its menu items |
| 11 | 4630B0–467850 | 86 | forced | 8 | 5 | **Building/status menu items**: BuildingAndStatusMenu 35, Synchrony::Actions 12 |
| 12 | 467890–4689D0 | 23 | probable | – | 0 | MouseState 12, WindowAndDirectDraw 7 |
| 13 | 468A10–4692E0 | 17 | probable | – | 0 | PencilRenderCore 11, key states |
| 14 | 4694A0–4699E0 | 15 | probable | – | 0 | UserTextHandler 15 |
| 15 | 469A30–469FA0 | 12 | probable | – | 0 | TextManager 6, FontSizeClass 5 |
| 16 | 46A050–479A60 | 279 | forced | 9 | 6 | **Core/IO**: STL 90, ResourceManager 33, GameCore 18, TextManager 16, LowLevelMemory 16, WindowAndDirectDraw 14 |
| 17 | 479AB0–47C400 | 49 | forced | – | 0 | **SoundSystem** 48 |
| 18 | 47C5D0–491680 | 226 | probable | 10 | 3 | **Synchrony**: Commands 113, GameSynchronyState 73, network menus |
| 19 | 4916C0–496B80 | 63 | forced | – | 0 | Menu text input, save/load and options menus |
| 20 | 496E20–4A9EB0 | 125 | probable | – | 0 | **PathFinding**: PathFindingState 115, Map::Navigation 6 |
| 21 | 4A9ED0–4B65F0 | 130 | forced | 11 | 0 | **Display elements and modals**: DisplayElements 27, MinimapViewState 12, MenuModalComposition 9 |
| 22 | 4B6640–4C6880 | 123 | forced | – | 0 | **MapProperties** 33 and the scenario editor menus |
| 23 | 4C68D0–4CE110 | 83 | probable | – | 0 | AICState 80 |
| 24 | 4CE1A0–4D55D0 | 115 | forced | 12 | 0 | **AIC**: AICState 109 |
| 25 | 4D5780–4E1F50 | 104 | forced | – | 0 | Credits 23, campaign, ranking and helper UI |
| 26 | 4E1FA0–4E8CF0 | 29 | probable | 13 | 0 | **ViewportRenderState** 29 |
| 27 | 4ECA30–4F1A60 | 43 | probable | 14 | 0 | **AIV**: AIVState 38 |
| 28 | 4F1BE0–4F3D60 | 56 | forced | 15 | 0 | **Landscape**: LandscapeState 29, Rocks 16, Trees 7 |
| 29 | 4F4020–4F6B20 | 25 | probable | – | 0 | Menu core: Menu, MenuHandlerState, MenuItem, MenuView |
| 30 | 4F6C60–517790 | 207 | forced | 16 | 8 | **TileMap**: TileMapState 182, WallAndPitchState 11, HoveredState 5 |
| 31 | 518130–51FA70 | 93 | probable | 17 | 2 | **TroopValueState** 92 |
| 32 | 51FB80–522160 | 25 | forced | – | 0 | TribesState 15, TroopValueState 10 |
| 33 | 5221A0–52BF40 | 103 | forced | – | 0 | **Tribes**: TribesState 97 |
| 34 | 52C570–52E120 | 13 | forced | 18 | 0 | **Wildlife**: WildlifeState 13 |
| 35 | 52E7B0–57BE10 | 293 | probable | 19 | 230 | **Units**: UnitsState 190, Map::Units `Update*` 87 |

Things the table shows [measured]:

- **A unit is a subsystem, not a class.** The state class and the free functions around it share a file
  (BuildingsState with `Map::Buildings::Update*`, UnitsState with `Map::Units::Update*`, Commands with
  GameSynchronyState). Our folder layout already mirrors most of them.
- **A class can be split over two units**: GameStateStructures (7, 8), TextEditorState (9, 10), AICState (23, 24),
  TribesState (32, 33) each have a forced boundary inside them. One class implemented in two `.cpp` files, or a
  unit boundary we place wrongly by a few functions (each forced boundary has a window, `unit-bounds.tsv` on the
  research branch).
- **230 of the 340 manifest entries lie in the Units file**, 26 in Buildings: the manifest covers two units well and
  most others not at all.

## Caveats

- The 17 probable starts come from a heuristic: a boundary is placed where the next 12 functions belong to
  classes the unit has not had so far and the unit's classes do not return. Bottom-up emission repeats a unit's own
  class sequence once per call depth, so a population that changes and stays changed is a likely new file, but it
  is not proof. Measure before relying on any of them (`tu_merge.py` across the proposed boundary).
- The true number of files is probably higher. The Rich header has 100 C++ objects; linking probes on the research
  branch put the static CRT and STL at 27–61 of them, which leaves roughly **40–73 game objects** [inferred]. The
  image proves 18, this design proposes 35. The large units (4, 16, 18, 30, 35) are the first candidates for further
  cuts; inside a proven span no cut is possible.
- 13 manifest names (BuildingAndStatusMenu items) did not resolve to an address and are not checked.
- Functions above 0x57CF90 (static CRT, the dynamic initialisers in `Global::Init` / `Meta`) are outside the design.

## What follows for the build

1. Replace the caller → callee manifest by a **unit list**: one wrapper per unit that includes its members' `.cpp`
   files (the wrapper generator of `function-visibility-units.py` already does this for groups). Source order inside a
   wrapper does not matter; membership does.
2. `/GL` shows a function callees the original did not have in its unit and so cannot express this. The `/GL`
   regressions measured so far are all cross-unit pairs in this design [measured]:
   `checkBuildingCanBePlacedHere` and `setConstructionGFXLayerBasedOnPlacementChecks` →
   `convertCommandBuildingTypeToBuildingType` (unit 30 → 2); `lightUpBuilding` and
   `updateGateDrawBridgeOpenCloseLogic` → `getBuildingSizeIndexMappingData` (2 → 30); the workshops →
   `updateBuildingPlacementRotationPreview` (2 → 30); `canUnitReachBuildingPerimeter` →
   `selectionContainsOnlyArabAssassins` (2 → 35); `lightUpBuilding` → `getFireEntityIDAtTile` (2 → 1).
3. Header inlines (`xyAreValid`, `translateXYToTile`, `isSameTeam`, `isAIPlayer`, the collateral thunk) need their
   own treatment: visible to every unit, giving none of them a register record.
4. Decide the open cuts by measurement, largest units first; each measured pair either joins two functions or adds a
   forced boundary, and the design tightens without anyone tuning source.
