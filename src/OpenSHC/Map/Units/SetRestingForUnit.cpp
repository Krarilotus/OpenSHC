#include "../Units.func.hpp"

#include "OpenSHC/Map/Buildings/BuildingsState.func.hpp"
#include "OpenSHC/Map/Units/UnitsState.func.hpp"
#include "OpenSHC/Map/Units/Pathfinding/DestinationNeededEnum.hpp"
#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"

#include "core/Fixes.hpp"

namespace OpenSHC {
namespace Map {

    using OpenSHC::WindowsHelper::Enums::BOOLEnum;

    // FUNCTION: STRONGHOLDCRUSADER 0x00549B30
    BOOLEnum Units::SetRestingForUnit(int unitID)
    {
#if OPENSHC_FIXES
        if (OPENSHC_FIX_ACTIVE(WORKERS_UNSTUCK) && DAT_UnitsState::instance.units[unitID].field_0x3f4 > 0
            && DAT_UnitsState::instance.units[unitID].tunnelerFinishedDigging != 0
            && DAT_UnitsState::instance.units[unitID].destinationNeeded
                == OpenSHC::Map::Units::Pathfinding::DNE_DESTINATION_HAS_BEEN_SET) {
            // Fix (smarter-pathing/workersUnstuck): a worker on a break whose way to the break building is blocked
            // waits for a new route (field_0x3f4) and retries for ever, so the break never ends -> stop it where it
            // stands as if it had arrived; with break time left it picks another building.
            DAT_UnitsState::instance.units[unitID].field_0x3f4 = 0;
            DAT_UnitsState::instance.units[unitID].tunnelerFinishedDigging = 0;
            DAT_UnitsState::instance.units[unitID].currentIndexInPathPlan = 0;
            DAT_UnitsState::instance.units[unitID].totalSizeOfPathPlan = 0;
            DAT_UnitsState::instance.units[unitID].movementCooldown = 0;
            DAT_UnitsState::instance.units[unitID].destinationX_2Unk = DAT_UnitsState::instance.units[unitID].x;
            DAT_UnitsState::instance.units[unitID].destinationXPosition = DAT_UnitsState::instance.units[unitID].x;
            DAT_UnitsState::instance.units[unitID].destinationY_2Unk = DAT_UnitsState::instance.units[unitID].y;
            DAT_UnitsState::instance.units[unitID].destinationYPosition = DAT_UnitsState::instance.units[unitID].y;
            DAT_UnitsState::instance.units[unitID].destinationTilePosition
                = DAT_UnitsState::instance.units[unitID].tile;
            if (DAT_UnitsState::instance.units[unitID].idle <= DAT_UnitsState::instance.units[unitID].target) {
                DAT_UnitsState::instance.units[unitID].destinationNeeded
                    = OpenSHC::Map::Units::Pathfinding::DNE_DESTINATION_NEEDED;
            }
        }
#endif
        DAT_UnitsState::instance.units[unitID].idle += 1;
        BOOLEnum restedEnough = FALSE;
        if (DAT_UnitsState::instance.units[unitID].idle > DAT_UnitsState::instance.units[unitID].target) {
            restedEnough = TRUE;
        }
        if (DAT_UnitsState::instance.units[unitID].destinationNeeded
            != OpenSHC::Map::Units::Pathfinding::DNE_DESTINATION_HAS_BEEN_SET) {
            DAT_UnitsState::instance.units[unitID].destinationNeeded
                = OpenSHC::Map::Units::Pathfinding::DNE_DESTINATION_HAS_BEEN_SET;
            int const buildingID
                = MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::pickARandomPositiveFearFactorBuilding,
                    DAT_BuildingsState::ptr)(DAT_UnitsState::instance.units[unitID].owner);
            if (buildingID != 0) {
                MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setDestinationForUnit, DAT_UnitsState::ptr)(
                    unitID, DAT_BuildingsState::instance.buildings[buildingID].buildingEntryX,
                    DAT_BuildingsState::instance.buildings[buildingID].buildingEntryY, 0);
            } else {
                // No positive fear factor building available, resume normal state
                DAT_UnitsState::instance.units[unitID].state.generic
                    = DAT_UnitsState::instance.units[unitID].cachedState;
                DAT_UnitsState::instance.units[unitID].destinationNeeded
                    = OpenSHC::Map::Units::Pathfinding::DNE_UNKNOWN_2;
            }
        }
        if (MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::hasUnitReachedDestination, DAT_UnitsState::ptr)(
                unitID)) {
            if (restedEnough) {
                // idle against target again, as the original tests it twice
                if (DAT_UnitsState::instance.units[unitID].idle > DAT_UnitsState::instance.units[unitID].target) {
                    DAT_UnitsState::instance.units[unitID].banked
                        = DAT_UnitsState::instance.units[unitID].idle - DAT_UnitsState::instance.units[unitID].target;
                }
                DAT_UnitsState::instance.units[unitID].field_0x2fe = 0;
                DAT_UnitsState::instance.units[unitID].state.generic
                    = DAT_UnitsState::instance.units[unitID].cachedState;
                DAT_UnitsState::instance.units[unitID].destinationNeeded
                    = OpenSHC::Map::Units::Pathfinding::DNE_UNKNOWN_2;
                return TRUE;
            }
            if (DAT_UnitsState::instance.units[unitID].unitTypeSpecificRestingState > 0
                && DAT_UnitsState::instance.units[unitID].field_0x2fe == 0) {
                DAT_UnitsState::instance.units[unitID].animationCycleNumber = 0;
                DAT_UnitsState::instance.units[unitID].state.generic
                    = DAT_UnitsState::instance.units[unitID].unitTypeSpecificRestingState;
                DAT_UnitsState::instance.units[unitID].field_0x2fe = 1;
                return FALSE;
            }
            DAT_UnitsState::instance.units[unitID].destinationNeeded
                = OpenSHC::Map::Units::Pathfinding::DNE_DESTINATION_NEEDED;
            DAT_UnitsState::instance.units[unitID].field_0x2fe = 0;
        }
        return TRUE;
    }

}
}
