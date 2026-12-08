# Native bugfixes (best-version branch)

This branch builds on `main` and adds fixes for known bugs of Stronghold Crusader 1.41 directly in the reimplemented
functions, instead of patching machine code at runtime the way UCP2 and UCP3 modules do. The aim is the "best version"
of the game: the original, plus the community's bugfixes, written as normal C++ next to the code they correct.

`main` stays the reference. Nothing here changes the byte-matching build:

- `cmake -DOPENSHC_FIXES=ON` compiles the fixes. The default is `OFF`, which leaves every function exactly as on `main`
  (100% stays 100% in reccmp).
- Every fix keeps the original code path next to it and can be switched on or off at runtime by its key. Fixes of
  real bugs start on; fixes that change how the game plays (kind BEHAVIOUR) start off.

## Where things are

| File | What it does |
|---|---|
| `src/core/FixList.hpp` | The list of fixes: code name, option key (the UCP change it replaces), and kind (BUG or BEHAVIOUR). |
| `src/core/Fixes.hpp` | `OPENSHC_FIXES`, `OPENSHC_FIX_ACTIVE(ID)` and the rules for writing a fix. |
| `src/core/Fixes.cpp` | The on/off table, starting from each fix's default. |
| `src/entry.cpp` | With fixes compiled, `require("OpenSHC.dll")` returns `setFix(key, on)` and `listFixes()`. |
| `ucp/init.lua` | Reads `fixes = { [key] = true/false }` from the module config and switches those fixes. |

## Writing a fix

```cpp
#include "core/Fixes.hpp"

void Something::doThing()
{
#if OPENSHC_FIXES
    if (OPENSHC_FIX_ACTIVE(LADDER_CLIMB)) {
        // Fix (ucp2-legacy/o_fix_ladderclimb): the original clears the move target when ...
        ...
    }
    else
#endif
    {
        // original code, unchanged
    }
}
```

1. Register the fix in `src/core/FixList.hpp`.
2. Keep the original code in place and unchanged. Check with `OPENSHC_FIXES=OFF` that the function still measures the
   same in reccmp as on `main`.
3. Say in a comment what the original does wrong and which UCP change the fix replaces.
4. Compile with `OPENSHC_FIXES=ON`.

## Using the fixes in the game

The DLL only runs the code of functions whose resolver is enabled. A fix therefore works in the game only when the
function it lives in is hooked: put its `.cpp` in `cmake/openshc-sources.txt.local`, run
`tools/reimplementation-helper/batch/enable_local_functions.py`, keep the data resolvers in `src/OpenSHC/Globals` off
(the game's own data must stay the only copy), build with `OPENSHC_FIXES=ON` and deploy the module.

A function OpenSHC hooks no longer runs the original bytes, so any UCP patch inside that function silently stops
working. Switch off the UCP option that a native fix replaces; the option key in `FixList.hpp` names it.

## State

36 fixes are written (see `FixList.hpp`); each was checked to leave its function unchanged with `OPENSHC_FIXES=OFF`
and to change it only at the UCP patch site with `OPENSHC_FIXES=ON`. None has been tested in the game yet.

Not written yet:

- `smarter-walls/stairs` and `stairsLowWalls`: need hooks in `processDamageToBuilding`.
- `worker-delivery-fix/reachable_delivery.workers` and `.ai_stores`: UCP decides by the caller's return address, which
  does not work once the callers are reimplemented. Natively the delivery callers and the AI heatmap have to pass that
  context to `buildingIsAccessible`.

Known gap: a few fixes keep per-unit or per-building state in static tables (LADDER_CLIMB, ASSASSINS_RESUME,
DOORS_UNSTUCK, WORKERS_JOBS_UNSTUCK). It is not cleared when a save is loaded or a new map starts; that needs a
"game started / loaded" hook in OpenSHC.
