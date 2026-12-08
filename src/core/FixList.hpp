// List of native bugfixes (X macro). See src/core/Fixes.hpp for how a fix is compiled and switched.
//
// OPENSHC_FIX_ENTRY(ID, KEY, KIND, DEFAULT)
//   ID      - name used in code: OPENSHC_FIX_ACTIVE(ID)
//   KEY     - option key, taken from the UCP change it replaces (UCP3 module/option or UCP2 legacy id)
//   KIND    - BUG: the original behaves wrongly (crash, duplication, stuck units, dead code path);
//             BEHAVIOUR: the original works as written, the fix changes how the game plays.
//   DEFAULT - true: on unless switched off. Bugs are on by default, behaviour changes are off.
//
// Every fix can be switched at runtime by its key (setFix). Keep the list sorted by ID within each section. Never
// rename a key: option files store them.

// AI
OPENSHC_FIX_ENTRY(AI_ACCESS, "ucp2-legacy/ai_access", BUG, true)
OPENSHC_FIX_ENTRY(AI_BUYWOOD, "ucp2-legacy/ai_buywood", BUG, true)
OPENSHC_FIX_ENTRY(AI_CRUSADER_ARCHERS_PITCH, "ucp2-legacy/ai_fix_crusader_archers_pitch", BUG, true)
OPENSHC_FIX_ENTRY(AI_LADDERMEN_ENCLOSED_KEEP, "ucp2-legacy/ai_fix_laddermen_with_enclosed_keep", BUG, true)
// Natively the same as AI_TETHERS (they differ only for player 0, who never gets here); kept for the UCP3 key.
OPENSHC_FIX_ENTRY(AI_NO_INITIAL_OX_TETHER, "ai-ox-tethers/disableInitialOxTether", BEHAVIOUR, false)
// UCP2 files this under AILords, off by default.
OPENSHC_FIX_ENTRY(AI_NOSLEEP, "ucp2-legacy/ai_nosleep", BEHAVIOUR, false)
OPENSHC_FIX_ENTRY(AI_REBUILD, "ucp2-legacy/ai_rebuild", BUG, true)
// UCP2 files this as a bugfix, on by default.
OPENSHC_FIX_ENTRY(AI_TETHERS, "ucp2-legacy/ai_tethers", BUG, true)
OPENSHC_FIX_ENTRY(AI_WALLS_OVER_UNITS, "build-over-workers/walls.ai_wall_units", BUG, true)
OPENSHC_FIX_ENTRY(HOPFARM_LIMIT, "hopfarm-limit-fix/hopfarm_limit_fix", BUG, true)

// Units and pathing
OPENSHC_FIX_ENTRY(APPLE_FARM_BLOCKING, "ucp2-legacy/u_fix_applefarm_blocking", BUG, true)
OPENSHC_FIX_ENTRY(ASSASSINS_RESUME, "smarter-pathing/assassinsResume", BUG, true)
OPENSHC_FIX_ENTRY(FIREMEN_SPREAD, "smarter-buildings/firemen.spread", BEHAVIOUR, false)
OPENSHC_FIX_ENTRY(HORSE_ARCHERS_RALLY, "smarter-recruits/horse-archers-rally", BUG, true)
OPENSHC_FIX_ENTRY(LADDER_CLIMB, "ucp2-legacy/o_fix_ladderclimb", BUG, true)
OPENSHC_FIX_ENTRY(MONKS_RALLY, "smarter-recruits/rally-monks-fix", BUG, true)
// Replaces a job worker after 5 failed routes to the same tile.
OPENSHC_FIX_ENTRY(WORKERS_JOBS_UNSTUCK, "smarter-pathing/workersJobsUnstuck", BEHAVIOUR, false)
OPENSHC_FIX_ENTRY(WORKERS_UNSTUCK, "smarter-pathing/workersUnstuck", BUG, true)

// Buildings, walls and gates
OPENSHC_FIX_ENTRY(DOORS_DYNAMIC, "smarter-buildings/doors.dynamic", BEHAVIOUR, false)
// Also runs the DOORS_UNSTUCK door walk, as the UCP3 module does.
OPENSHC_FIX_ENTRY(DOORS_STORAGE, "smarter-buildings/doors.storage", BEHAVIOUR, false)
OPENSHC_FIX_ENTRY(DOORS_UNSTUCK, "smarter-buildings/doors.unstuck", BUG, true)
OPENSHC_FIX_ENTRY(GATEHOUSE_DETECTION_CENTRED, "smarter-gatehouses/detection.centred", BEHAVIOUR, false)
OPENSHC_FIX_ENTRY(GATEHOUSE_DETECTION_REACHABLE, "smarter-gatehouses/detection.reachable_only", BEHAVIOUR, false)
OPENSHC_FIX_ENTRY(GATEHOUSE_LIVING_OCCUPANTS, "gatehouse-capture-fix/living_gatehouse_occupants", BUG, true)
OPENSHC_FIX_ENTRY(RAPID_DELETION, "ucp2-legacy/o_fix_rapid_deletion_bug", BUG, true)
OPENSHC_FIX_ENTRY(WALL_CRENELLATION_HEIGHTS, "smarter-walls/crenellationHeights", BUG, true)
OPENSHC_FIX_ENTRY(WALL_CRENELLATIONS, "smarter-walls/crenellations", BUG, true)

// Map layers
OPENSHC_FIX_ENTRY(MOAT_SELECTION_BOUNDS, "map-layer-fixes/moat_selection", BUG, true)
OPENSHC_FIX_ENTRY(REGION_VISITED_16BIT, "map-layer-fixes/region_visited", BUG, true)

// Game setup, multiplayer and interface
OPENSHC_FIX_ENTRY(LOBBY_MAP_DESCRIPTIONS, "interface-visual-fixes/lobby_map_descriptions", BUG, true)
OPENSHC_FIX_ENTRY(MAP_SENDING, "ucp2-legacy/o_fix_map_sending", BUG, true)
// Only the archer-flag part of UCP's single map_settings switch.
OPENSHC_FIX_ENTRY(SCENARIO_ARCHER_FLAG, "scenario-settings-fix/map_settings.archer_flag", BUG, true)

// Audio
// Restores unused Arabian engineer speech; also changes siege-engine speech in the 2nd historic campaign.
OPENSHC_FIX_ENTRY(ARABIAN_ENGINEER_SPEECH, "ucp2-legacy/o_restore_arabian_engineer_speech", BEHAVIOUR, false)
// Needs initMiles, soundRelatedMethod1 and drawLoadingBarUnk hooked together.
OPENSHC_FIX_ENTRY(REMOVE_MUSIC_THREAD, "framework/fixes.threading.removeMusicThread", BUG, true)
OPENSHC_FIX_ENTRY(STARTUP_SFX_VOLUME, "audio-fixes/startup_sfx_volume", BUG, true)
OPENSHC_FIX_ENTRY(VIDEO_FX_VOLUME, "audio-fixes/video_fx_volume", BUG, true)

// Not written yet (see FIXES.md):
//   WALL_STAIRS / WALL_STAIRS_LOW_WALLS (smarter-walls/stairs, stairsLowWalls) - needs processDamageToBuilding hooks.
//   WORKER_REACHABLE_DELIVERY, AI_REACHABLE_STORES (worker-delivery-fix/reachable_delivery.*) - UCP decides by the
//   caller's return address; natively the delivery callers and the AI heatmap must pass the context instead.
