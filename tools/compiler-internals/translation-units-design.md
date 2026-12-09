# The translation units the original probably had

*Design draft, 2026-12-08, revised the same day after Gynt's question about inlined functions. Input:
`cmake/function-visibility.txt` on main (1291076e8) and the image evidence from branch `research/unit-map`
(`unit_image.py`, `unit_evidence.py`, `unit_map.py`). Data: `cmake/translation-units-proposed.tsv` (one row per unit)
and `cmake/translation-units-functions.tsv` (every game function with its unit, `H` = header function). Scripts:
`tools/compiler-internals/unit_design.py`, `inline_scan.py`, the compiler probes in `inline_probe/`, the evidence
files in `unit-data/` and the drop test in `droptest/`. `REPRODUCE.md` has the commands.*

Every statement is marked **[measured]** (computed from the image, the manifest or a compile), **[read]** (taken from
an earlier measurement in the repo), **[inferred]** (follows from measured facts under a stated assumption) or
**[guess]**.

## What the design rests on

1. **A unit is one contiguous address range** [inferred: the linker places an object's functions together, in object
   order], and inside a unit every callee lies below its caller (`c2` emits a unit bottom-up) [measured on synthetic
   units, 40 of 40, on `research/unit-map`].
2. **Same-unit proof**: the original keeps eax/ecx/edx alive across a call. 261 call sites in 212 caller/callee pairs
   do [measured]. Overlapping proofs merge into **19 proven spans** holding 1,784 of the 3,280 game functions.
3. **Different-unit proof**: an upward call (callee above its caller, outside a call cycle), or a register reloaded
   around a call whose callee leaves it alone. Every such pair needs a unit start between its two ends. The fewest
   starts that satisfy all of them is 17, so the original had **at least 18 units** [measured].
4. **Header functions are outside all of this** (next section): their address is not their unit, and a call to one is
   neither unit-mate nor boundary evidence.
5. **The manifest** adds what the image cannot show: a pair that only matches when the caller sees the callee.

## Inlined functions

The original inlines small functions; our sources cannot, because every call goes through the FunctionResolver, so
they write the inlined body out by hand. What the image and the compiler say about it:

**The original was compiled with `/Ob1`** [measured + inferred]. Among the 212 kept-register pairs, 32 have a callee
of at most 32 bytes (`returnFalseStub` 5 bytes, `SetTribesPatrolButtonPressed` 10, `getBuildingStorageTypeForResourceType`
14). The compiler knew those bodies - it kept a register across the call - and still emitted a call. The bundled
`cl` with plain `/O2` (which implies `/Ob2`) expands such a callee; with `/O2 /Ob1` it emits exactly the original's
shape, a call with `this` kept in ecx (`inline_probe/probe.cpp`). So in the original, an inlined body always means
*declared inline* (or defined in the class body), never "happened to be in the same file". **Inlining is therefore
no evidence for unit-mates; it is evidence for a header.** (Our CMake flags are `/O2` alone. That is harmless while
calls go through the resolver; a build that calls unit-mates directly would need `/Ob1`.)

**The functions the image starts with are header functions** [measured]. `inline_scan.py` looks for a function's
body with the object's address folded in (`[ecx + off]` becomes `[ABS + off]`), next to the body's constants:

| function | address | body found inlined in | called out of line from |
|---|---|---|---|
| `ViewportRenderState::xyAreValid` | 0x401000 | 123 functions in 13 units | 21 functions in 7 units |
| `ViewportRenderState::translateXYToTile` | 0x401040 | 356 functions in 19 units | 4 functions in 1 unit |
| `GameStateStructures::isSameTeam` | 0x401090 | 99 functions in 21 units | 1 function |
| `GameSynchronyState::isAIPlayer` | 0x4010B0 | 47 functions in 17 units | 14 functions in 7 units |

Without `/GL` a body can only be expanded where it is visible, so a body expanded in 13-21 translation units sat in
a header. (The scan cannot tell an expanded inline function from the same expression written by hand or by a
macro; the next point is what separates them.)

**Why they lie at 0x401000** [measured]. `cl` emits an inline function that a file *uses* as a COMDAT in that file's
object, in front of the file's own functions, even when every use was expanded (`probe2.cpp`, `probe3.cpp`: no call
left, the COMDAT is in the object; a class-body function that is never used is not emitted). The linker keeps the
first object's copy. So a header function lies at the front of the first unit that uses it: all five leading
functions are used by the Entities code that follows them (unit 1 holds expanded copies of `xyAreValid` in 5
functions, `translateXYToTile` in 7, `isSameTeam` in 1, `isAIPlayer` in 1, and calls the collateral thunk).
The same rule sorts out false hits of the scan: `isMouseInsideBox` (0x4680C0) and `findAITeamMate` (0x459700) have
look-alike code in 8 units each but lie *above* units that call them, so they are ordinary functions and the
look-alikes are hand-written.

**A third visibility state** [read: main, #536]. For a call that was not expanded, the caller's code shows what it
knew about the callee:

| the caller saw | registers across the call | values read from globals |
|---|---|---|
| a plain body in its own unit | kept where the callee leaves them | kept |
| an `inline` body, not expanded | not kept: `this` is loaded again | kept |
| only a declaration (other unit) | not kept | read again |

`getBuildingResourceAmountByUid` (0x409330) is the documented case: six unit updates load `this` again behind a call
of it, without a slot reload, and match only with the getter defined `inline` and visible. It lies in front of the
Buildings unit, the first unit that uses it, as the COMDAT rule predicts. A forced not-expanded call to a class-body
function confirms the middle row: the caller saves `this` in esi (`probe.cpp`, `hrun_forced`).
No caller keeps a register across `xyAreValid` (21 callers) or `isAIPlayer` (14 callers) [measured], which is the
middle or the bottom row for every one of them.

**Does this support or refute the layout?** It supports it, and corrects the first draft in three places:

1. The draft counted the five leading functions as members of unit 1. They are header functions; so is the getter
   in front of unit 2. `HEADER` in `unit_design.py` lists the six; they are unit `H` in the data.
2. The draft read the manifest entries that name those callees as a contradiction ("they merge the whole image into
   one unit") and proposed to drop them. They are the middle row of the table: the caller must see an `inline` body.
   With the six set aside, **all 317 remaining entries lie inside one design unit each, none crosses a forced
   boundary, and none is contradicted by a reload** [measured] - before, 22 crossed and 3 were contradicted.
3. A new boundary signal: a header function's out-of-line copy marks the *front* of a unit. The upward calls only
   say that Buildings starts somewhere in 0x407190-0x40C5F0 (19 possible places); the getter at 0x409330, directly
   in front of proven span 2, pins it to one.

What it does not settle [open]: why one call site is expanded and the next is not (`UpdateFletcher` has the getter's
test in place at 0x54DADF and a call of it at 0x54DF08; three functions both call `xyAreValid` and hold a copy), and
which units included which header. `xyAreValid.cpp` and `isAIPlayer.cpp` are plain definitions on main; by the
table they should be `inline` like the getter, and build C of the drop test below shows that this costs nothing.

## The drop test: are the entries that name header functions needed?

`droptest/droptest.sh`, in a worktree with visibility units ON, 135 functions in the build (30 `Map::Units::Update*`
functions, `MenuItemActionHandler_Roundtable_Main` and their finished callees), built twice [measured]:

- **A**: `function-visibility.txt` as committed;
- **B**: the same without the 23 entries of `Map::Units::Update*` and `Roundtable_Main` whose callee is `xyAreValid`,
  `isAIPlayer` or `getBuildingResourceAmountByUid`. (The worktree is `improve-r2/units-update`, which has one such
  entry more than main, `UpdateLord` -> `isAIPlayer`.)

20 functions are worse in B, none is better, the other 115 are equal
(`droptest/without-entries-vs-committed.txt`):

| the caller lists | functions worse without the entry | A → B |
|---|---:|---|
| `getBuildingResourceAmountByUid` | 11 | PoleTurner 100 → 83.9, Fletcher 100 → 88.5, Brewer 100 → 93.5, Miller 100 → 95.8, Baker 100 → 96.7, QuarryWorker 97.7 → 96.8, Innkeeper 100 → 97.3, Tanner 100 → 97.6, Armorer 100 → 98.0, Blacksmith 100 → 98.2, Woodcutter 100 → 98.3 |
| `xyAreValid` | 5 | Maceman 98.8 → 90.0, Slave 100 → 91.1, Pikeman 100 → 91.9, Spearman 94.6 → 91.8, CrusaderArcher 100 → 96.9 |
| `isAIPlayer` | 3 | Trebuchet 100 → 89.3, Catapult 100 → 94.2, Lord 78.2 → 75.6 |
| all three | 1 | Engineer 100 → 88.1 |

That is every `Update*` caller in the build. `Roundtable_Main` is equal in both. The entry of
`Map::Buildings::UpdateIronMine` was kept: it is a Buildings function, and it was not in the build.

So the callers produce the original's code only when they see these bodies - and a function in the Units file can
only see a body of another file if that body is in a header.

**C**: the manifest as committed, with `xyAreValid` and `isAIPlayer` defined `inline` like the getter
(`droptest/droptest2.sh`): all 135 functions read the same as in A, except `UpdateLord` 78.2 -> 78.3
(`droptest/inline-vs-committed.txt`). So an `inline` body is enough for every caller in this build, which is what a
unit list needs: a plain body can only be compiled into one unit - the reason these entries pull their callers
into one group today - while an `inline` one can be included by every unit that saw the header.


## What `function-visibility.txt` says, checked against the image

353 caller → callee lines, 340 resolved to addresses [measured]:

| | entries | meaning |
|---|---:|---|
| register kept across this call in the original | 91 | proven unit-mates |
| callee below caller, no register trace | 196 | consistent; evidence is our reccmp measurement only |
| no direct call from caller to callee in the image | 30 | a callee's callee, listed because a callee's kill set includes its own callees' (e.g. `UpdateWoodcutter` → `setupUnitSharingTileIDs`) |
| callee is a header function | 23 | the caller needs to see an `inline` body; no unit evidence |

The 317 unit-mate entries alone form 11 groups over 1,338 functions; 230 of them lie in the Units file and 25 in
Buildings, so the manifest covers two units well and most others not at all.

## The design: 36 units and 6 header functions

`cmake/translation-units-proposed.tsv`. A unit start is **forced** when the image demands a boundary there
(18 units), **probable** when the class population changes for good at a place where a boundary is allowed
[a heuristic, see Caveats]. "Proven span" = the part of the unit the register evidence covers.

| # | range | fn | start | proven span | manifest entries | classes |
|---:|---|---:|---|---|---:|---|
| 1 | 4010E0–4087C0 | 83 | forced | 1 | 1 | EntityState 47, Map::Entities 32, Map::Version 4 |
| 2 | 408E10–409300 | 11 | probable | – | 0 | BinkControlClass 8, DirectionAlgorithmState 1, ViewportRenderState 1, TileMapState 1 |
| 3 | 409370–424310 | 263 | forced | 2 | 25 | BuildingsState 164, Map::Buildings 79, Map::Version 19, IO 1 |
| 4 | 424320–4246B0 | 15 | probable | – | 0 | TextManager 15 |
| 5 | 4246E0–449B30 | 314 | probable | 3 | 1 | UI::BuildingMenus 79, UI::Helpers 19, UI::MenuItems::Unused 19, UI::MenuItems::BuildingAndStatusMenu 18, UI::MenuItems::LobbyMenu 17, UI::MenuItems::InGameMenu 11 |
| 6 | 449C40–44C740 | 38 | forced | 4 | 0 | SFXState 26, Audio::SFX 5, UI::GreatestLord 3, Map::Version 2, Audio 1, Game 1 |
| 7 | 44C7E0–455C60 | 59 | probable | 5 | 4 | TextureRenderCore 54, Rendering 3, UI::Rendering 2 |
| 8 | 455D40–4572A0 | 20 | probable | – | 0 | GameStateStructures 20 |
| 9 | 4574C0–45CD10 | 83 | forced | 6 | 2 | GameStateStructures 80, Map::Version 3 |
| 10 | 45D060–45D9E0 | 18 | probable | – | 0 | TextEditorState 16, Global 1, AlphaAndButtonSurface 1 |
| 11 | 45DA20–462FF0 | 33 | forced | 7 | 0 | TextEditorState 25, UI::MenuItems::TextEditor 5, AlphaAndButtonSurface 2, UI::MenuItems::DisplayScenarioHelpText 1 |
| 12 | 4630B0–467850 | 86 | forced | 8 | 5 | UI::MenuItems::BuildingAndStatusMenu 35, Synchrony::Actions 12, UI::Helpers 9, ? 9, AlphaAndButtonSurface 5, UI::Rendering 5 |
| 13 | 467890–4689D0 | 23 | probable | – | 0 | MouseState 12, WindowAndDirectDraw 7, Rendering 1, Synchrony 1, Global::Init 1, WindowInformation 1 |
| 14 | 468A10–4692E0 | 17 | probable | – | 0 | PencilRenderCore 11, ScrollingHandler 3, ModifierKeyState 2, InsertKeyState 1 |
| 15 | 4694A0–4699E0 | 15 | probable | – | 0 | UserTextHandler 15 |
| 16 | 469A30–469FA0 | 12 | probable | – | 0 | TextManager 6, FontSizeClass 5, Global 1 |
| 17 | 46A050–479A60 | 279 | forced | 9 | 6 | ? 90, ResourceManager 33, GameCore 18, TextManager 16, LowLevelMemory 16, WindowAndDirectDraw 14 |
| 18 | 479AB0–47C400 | 49 | forced | – | 0 | SoundSystem 48, Audio::MSS 1 |
| 19 | 47C5D0–491680 | 226 | probable | 10 | 3 | Synchrony::Commands 113, GameSynchronyState 73, UI::MenuItems::ChooseNetworkServiceProvider 9, UI::MenuItems::FindingNetworkSessions 5, UI::MenuItems::Chat 5, Synchrony 4 |
| 20 | 4916C0–496B80 | 63 | forced | – | 0 | MenuTextInputState 8, UI::MenuItems::SaveLoadMap 7, UI::MenuItems::OptionsMenu 4, UI::MenuItems::GameplayOptions 4, UI::MenuItems::SoundOptions 4, UI::MenuItems::IdentityOptions 3 |
| 21 | 496E20–4A9EB0 | 125 | probable | – | 0 | PathFindingState 115, Map::Navigation 6, MenuModalComposition 3, MenuModal 1 |
| 22 | 4A9ED0–4B65F0 | 130 | forced | 11 | 0 | UI::DisplayElements 27, MinimapViewState 12, MenuModalComposition 9, Synchrony::Actions 6, UI::MenuItems::InGameMenu 4, UI::MenuItems::OverlaySlider 3 |
| 23 | 4B6640–4C6880 | 123 | forced | – | 0 | MapPropertiesState 33, UI::Helpers 12, UI::MenuItems::EditScenario 11, UI::MenuItems::General 8, MinimapViewState 7, AIMessageQueue 7 |
| 24 | 4C68D0–4CE110 | 83 | probable | – | 0 | AICState 80, Game::Skirmish 2, Synchrony 1 |
| 25 | 4CE1A0–4D55D0 | 115 | forced | 12 | 0 | AICState 109, Game::Skirmish 3, IO 2, UI::MenuViews::GameLost 1 |
| 26 | 4D5780–4E1F50 | 104 | forced | – | 0 | UI::Credits 23, UI::Helpers 13, UI::Rendering 10, UI::MenuItems::RankingGames 4, UI::MenuViews::CampaignUnk 3, UI::MenuViews::CrusadeEndscreen 3 |
| 27 | 4E1FA0–4E8CF0 | 29 | probable | 13 | 0 | ViewportRenderState 29 |
| 28 | 4ECA30–4F1A60 | 43 | probable | 14 | 0 | AIVState 38, AICState 4, LandscapeState 1 |
| 29 | 4F1BE0–4F3D60 | 56 | forced | 15 | 0 | LandscapeState 29, Map::Rocks 16, Map::Trees 7, Map::Version 4 |
| 30 | 4F4020–4F6B20 | 25 | probable | – | 0 | Menu 5, MenuHandlerState 5, MenuItem 3, BottomLeftTextDisplayState 3, MenuView 2, UI::Rendering 2 |
| 31 | 4F6C60–517790 | 207 | forced | 16 | 8 | TileMapState 182, WallAndPitchState 11, Map::Version 9, HoveredState 5 |
| 32 | 518130–51FA70 | 93 | probable | 17 | 2 | TroopValueState 92, Map::Units 1 |
| 33 | 51FB80–522160 | 25 | forced | – | 0 | TribesState 15, TroopValueState 10 |
| 34 | 5221A0–52BF40 | 103 | forced | – | 0 | TribesState 97, Map::Version 3, WildlifeState 3 |
| 35 | 52C570–52E120 | 13 | forced | 18 | 0 | WildlifeState 13 |
| 36 | 52E7B0–57BE10 | 293 | probable | 19 | 230 | UnitsState 190, Map::Units 87, Map::Version 13, Map::Navigation 1, UI::Helpers 1, Global 1 |

What the table shows [measured]:

- **A unit is a subsystem, not a class.** The state class and the free functions around it share a file
  (BuildingsState with `Map::Buildings::Update*`, UnitsState with `Map::Units::Update*`, Commands with
  GameSynchronyState). Our folder layout already mirrors most of them.
- **A class can be split over two units**: GameStateStructures, TextEditorState, AICState and TribesState each have a
  forced boundary inside them. One class implemented in two `.cpp` files, or a boundary that is off by a few
  functions (each forced boundary has a window, `unit-bounds.tsv` on the research branch).
- **The `/GL` regressions measured so far are all cross-unit pairs**: `checkBuildingCanBePlacedHere` and
  `setConstructionGFXLayerBasedOnPlacementChecks` → `convertCommandBuildingTypeToBuildingType` (TileMap → Buildings),
  `lightUpBuilding` and `updateGateDrawBridgeOpenCloseLogic` → `getBuildingSizeIndexMappingData` (Buildings →
  TileMap), the workshops → `updateBuildingPlacementRotationPreview`, `canUnitReachBuildingPerimeter` →
  `selectionContainsOnlyArabAssassins` (Buildings → Units), `lightUpBuilding` → `getFireEntityIDAtTile`.

## Caveats

- The probable starts come from a heuristic: a boundary is placed where the next 12 functions belong to classes
  the unit has not had so far and the unit's classes do not return. Bottom-up emission repeats a unit's own class
  sequence once per call depth, so a population that changes and stays changed is a likely new file, but it is not
  proof. Measure before relying on any of them (`tu_merge.py` across the proposed boundary).
- The true number of files is probably higher. The Rich header has 100 C++ objects; linking probes on the research
  branch put the static CRT and STL at 27-61 of them, which leaves roughly **40-73 game objects** [inferred]. The
  image proves 18. The large units are the first candidates for further cuts; inside a proven span none is possible.
- More header functions exist than the six listed. A general detector was tried and is not reliable: small bodies
  share their field accesses with ordinary code, and it reports hand-written look-alikes. Candidates are functions at
  the front of a unit that no caller keeps a register across.
- 13 manifest names (BuildingAndStatusMenu items) did not resolve to an address and are not checked.
- Functions above 0x57CF90 (static CRT, the dynamic initialisers in `Global::Init` / `Meta`) are outside the design.

## What follows for the build

1. Replace the caller → callee manifest by two lists, both written by `unit_design.py` from the image and the
   manifest: a **unit list** (one wrapper per unit that includes its members' `.cpp` files; the generator of
   `function-visibility-units.py` already builds wrappers for groups) and a **header list** (functions defined
   `inline`, included by the wrappers of the units that saw them). Source order inside a wrapper does not matter;
   membership does.
2. `/GL` cannot express either list: it shows a function every callee on the list, also those of other units.
3. Decide the open cuts by measurement, largest units first. Each measured pair either joins two functions or adds a
   forced boundary, and the design tightens without anyone tuning source.
