// List of native bugfixes (X macro). See src/core/Fixes.hpp for how a fix is compiled and switched.
//
// OPENSHC_FIX_ENTRY(ID, KEY, KIND)
//   ID   - name used in code: OPENSHC_FIX_ACTIVE(ID)
//   KEY  - option key, taken from the UCP change it replaces (UCP3 module/option or UCP2 legacy id)
//   KIND - BUG: the original behaves wrongly (crash, duplication, stuck units, dead code path);
//          BEHAVIOUR: the original works as written, the fix changes how the game plays.
//
// Every fix is on by default when the build has OPENSHC_FIXES=ON and can be switched off at runtime by its key.
// Keep the list sorted by ID within each section. Never reuse or renumber an ID: saves and replays do not store
// them, but option files do store the keys.

// AI
OPENSHC_FIX_ENTRY(AI_ACCESS, "ucp2-legacy/ai_access", BUG)
OPENSHC_FIX_ENTRY(AI_BUYWOOD, "ucp2-legacy/ai_buywood", BUG)
OPENSHC_FIX_ENTRY(AI_CRUSADER_ARCHERS_PITCH, "ucp2-legacy/ai_fix_crusader_archers_pitch", BUG)
OPENSHC_FIX_ENTRY(AI_LADDERMEN_ENCLOSED_KEEP, "ucp2-legacy/ai_fix_laddermen_with_enclosed_keep", BUG)
OPENSHC_FIX_ENTRY(AI_NO_INITIAL_OX_TETHER, "ai-ox-tethers/disableInitialOxTether", BEHAVIOUR)
OPENSHC_FIX_ENTRY(AI_NOSLEEP, "ucp2-legacy/ai_nosleep", BUG)
OPENSHC_FIX_ENTRY(AI_REACHABLE_STORES, "worker-delivery-fix/reachable_delivery.ai_stores", BUG)
OPENSHC_FIX_ENTRY(AI_REBUILD, "ucp2-legacy/ai_rebuild", BUG)
OPENSHC_FIX_ENTRY(AI_TETHERS, "ucp2-legacy/ai_tethers", BEHAVIOUR)
OPENSHC_FIX_ENTRY(AI_WALLS_OVER_UNITS, "build-over-workers/walls.ai_wall_units", BUG)
OPENSHC_FIX_ENTRY(HOPFARM_LIMIT, "hopfarm-limit-fix/hopfarm_limit_fix", BUG)

// Units and pathing
OPENSHC_FIX_ENTRY(APPLE_FARM_BLOCKING, "ucp2-legacy/u_fix_applefarm_blocking", BUG)
OPENSHC_FIX_ENTRY(ASSASSINS_RESUME, "smarter-pathing/assassinsResume", BUG)
OPENSHC_FIX_ENTRY(FIREMEN_SPREAD, "smarter-buildings/firemen.spread", BEHAVIOUR)
OPENSHC_FIX_ENTRY(HORSE_ARCHERS_RALLY, "smarter-recruits/horse-archers-rally", BUG)
OPENSHC_FIX_ENTRY(LADDER_CLIMB, "ucp2-legacy/o_fix_ladderclimb", BUG)
OPENSHC_FIX_ENTRY(MONKS_RALLY, "smarter-recruits/rally-monks-fix", BUG)
OPENSHC_FIX_ENTRY(WORKER_REACHABLE_DELIVERY, "worker-delivery-fix/reachable_delivery.workers", BUG)
OPENSHC_FIX_ENTRY(WORKERS_JOBS_UNSTUCK, "smarter-pathing/workersJobsUnstuck", BUG)
OPENSHC_FIX_ENTRY(WORKERS_UNSTUCK, "smarter-pathing/workersUnstuck", BUG)

// Buildings, walls and gates
OPENSHC_FIX_ENTRY(DOORS_DYNAMIC, "smarter-buildings/doors.dynamic", BEHAVIOUR)
OPENSHC_FIX_ENTRY(DOORS_STORAGE, "smarter-buildings/doors.storage", BUG)
OPENSHC_FIX_ENTRY(DOORS_UNSTUCK, "smarter-buildings/doors.unstuck", BUG)
OPENSHC_FIX_ENTRY(GATEHOUSE_DETECTION_CENTRED, "smarter-gatehouses/detection.centred", BEHAVIOUR)
OPENSHC_FIX_ENTRY(GATEHOUSE_DETECTION_REACHABLE, "smarter-gatehouses/detection.reachable_only", BEHAVIOUR)
OPENSHC_FIX_ENTRY(GATEHOUSE_LIVING_OCCUPANTS, "gatehouse-capture-fix/living_gatehouse_occupants", BUG)
OPENSHC_FIX_ENTRY(RAPID_DELETION, "ucp2-legacy/o_fix_rapid_deletion_bug", BUG)
OPENSHC_FIX_ENTRY(WALL_CRENELLATION_HEIGHTS, "smarter-walls/crenellationHeights", BUG)
OPENSHC_FIX_ENTRY(WALL_CRENELLATIONS, "smarter-walls/crenellations", BUG)
OPENSHC_FIX_ENTRY(WALL_STAIRS_LOW_WALLS, "smarter-walls/stairsLowWalls", BUG)

// Map layers
OPENSHC_FIX_ENTRY(MOAT_SELECTION_BOUNDS, "map-layer-fixes/moat_selection", BUG)
OPENSHC_FIX_ENTRY(REGION_VISITED_16BIT, "map-layer-fixes/region_visited", BUG)

// Game setup, multiplayer and interface
OPENSHC_FIX_ENTRY(LOBBY_MAP_DESCRIPTIONS, "interface-visual-fixes/lobby_map_descriptions", BUG)
OPENSHC_FIX_ENTRY(MAP_SENDING, "ucp2-legacy/o_fix_map_sending", BUG)
OPENSHC_FIX_ENTRY(SCENARIO_ARCHER_FLAG, "scenario-settings-fix/map_settings.archer_flag", BUG)

// Audio
OPENSHC_FIX_ENTRY(ARABIAN_ENGINEER_SPEECH, "ucp2-legacy/o_restore_arabian_engineer_speech", BUG)
OPENSHC_FIX_ENTRY(REMOVE_MUSIC_THREAD, "framework/fixes.threading.removeMusicThread", BUG)
OPENSHC_FIX_ENTRY(STARTUP_SFX_VOLUME, "audio-fixes/startup_sfx_volume", BUG)
OPENSHC_FIX_ENTRY(VIDEO_FX_VOLUME, "audio-fixes/video_fx_volume", BUG)
