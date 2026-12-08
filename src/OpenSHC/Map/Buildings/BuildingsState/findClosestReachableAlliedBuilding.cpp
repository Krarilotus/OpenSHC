#include "../BuildingsState.func.hpp"

#include "OpenSHC/Map/Navigation/DirectionAlgorithmState.func.hpp"
#include "OpenSHC/Map/Navigation/PathFindingState.func.hpp"
#include "OpenSHC/Map/Buildings/BuildingLogicalState.hpp"
#include "OpenSHC/Map/Units/UnitType.hpp"

#include "OpenSHC/Globals/DAT_DirectionAlgorithmState.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

#include "core/Fixes.hpp"

namespace OpenSHC {
namespace Map {
    namespace Buildings {

#if OPENSHC_FIXES
        // smarter-buildings firemen.tiles default: tiles added to a fire's distance per fireman already on it.
        int const FIREMEN_SPREAD_PENALTY = 20;
        // A firefighter's states while running to a fire and while putting it out.
        short const FIREMAN_GOING_TO_FIRE = 3;
        short const FIREMAN_FIGHTING_FIRE = 4;
#endif

        // FUNCTION: STRONGHOLDCRUSADER 0x00410B10
        int BuildingsState::findClosestReachableAlliedBuilding(int unitID)
        {
            int closestBuildingID = 0;
            int closestDistance = 1000;
            int const fromArea
                = DAT_TileMapState::instance.PathConnectionLayer[DAT_UnitsState::instance.units[unitID].tile];
            for (int buildingID = 1; buildingID < this->maxBuildingsCount; ++buildingID) {
                if (this->buildings[buildingID].logicalState == 0
                    || this->buildings[buildingID].logicalState == BLS_REMOVE) {
                    continue;
                }
                if (DAT_GameState::instance.mapAndTime.playerTeams[this->buildings[buildingID].owner]
                    != DAT_GameState::instance.mapAndTime.playerTeams[DAT_UnitsState::instance.units[unitID].owner]) {
                    continue;
                }
                if (this->buildings[buildingID].fireDuration == 0) {
                    continue;
                }
                MACRO_CALL_MEMBER(Navigation::DirectionAlgorithmState_Func::setAxisBasedDistanceResult,
                    DAT_DirectionAlgorithmState::ptr)(DAT_UnitsState::instance.units[unitID].x,
                    DAT_UnitsState::instance.units[unitID].y, this->buildings[buildingID].buildingEntryX,
                    this->buildings[buildingID].buildingEntryY);
#if OPENSHC_FIXES
                if (OPENSHC_FIX_ACTIVE(FIREMEN_SPREAD)) {
                    // Fix (smarter-buildings/firemen.spread): every fireman picks the nearest fire, so all of them
                    // run to the same one while other fires burn on -> each other fireman already heading for or
                    // fighting this fire makes it look FIREMEN_SPREAD_PENALTY tiles further away.
                    int others = 0;
                    for (int otherID = 1; otherID < DAT_UnitsState::instance.maxUnitCount; ++otherID) {
                        if (otherID == unitID
                            || DAT_UnitsState::instance.units[otherID].unitType != Units::UT_FIREFIGHTER
                            || DAT_UnitsState::instance.units[otherID].logicalState == 0) {
                            continue;
                        }
                        if (DAT_UnitsState::instance.units[otherID].state.generic != FIREMAN_GOING_TO_FIRE
                            && DAT_UnitsState::instance.units[otherID].state.generic != FIREMAN_FIGHTING_FIRE) {
                            continue;
                        }
                        if ((ushort)DAT_UnitsState::instance.units[otherID]
                                    .targetedUnitID__OR__engineerMannedSiegeEngineRef
                                == buildingID
                            && DAT_UnitsState::instance.units[otherID]
                                    .targetedUnitUIDUnk_OR_someAppearTileUnk_OR_buildingUID_OR_pitchDitchUID_OR_entityUID
                                == this->buildings[buildingID].uid) {
                            ++others;
                        }
                    }
                    DAT_DirectionAlgorithmState::instance.distanceHigh += others * FIREMEN_SPREAD_PENALTY;
                }
#endif
                if (DAT_DirectionAlgorithmState::instance.distanceHigh >= closestDistance) {
                    continue;
                }
                int const tile
                    = DAT_ViewportRenderState::instance.translationMatrix[this->buildings[buildingID].buildingEntryY]
                          .addXgetTile
                    + this->buildings[buildingID].buildingEntryX;
                if (MACRO_CALL_MEMBER(Navigation::PathFindingState_Func::calculateCanPlayerUnitsNavigateToAreaFromArea,
                        DAT_PathFindingState::ptr)(DAT_UnitsState::instance.units[unitID].owner, fromArea,
                        DAT_TileMapState::instance.PathConnectionLayer[tile], 0)
                    != 0) {
                    closestDistance = DAT_DirectionAlgorithmState::instance.distanceHigh;
                    closestBuildingID = buildingID;
                }
            }
            if (closestBuildingID != 0) {
                return closestBuildingID;
            }
            return 0;
        }

    }
}
}
