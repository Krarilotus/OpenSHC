#include "../UnitsState.func.hpp"

#include "OpenSHC/Map/Buildings/BuildingsState.func.hpp"
#include "OpenSHC/Map/LandscapeState.func.hpp"
#include "OpenSHC/Map/Navigation/PathFindingState.func.hpp"
#include "OpenSHC/Rendering/ViewportRenderState.func.hpp"
#include "OpenSHC/Map/Buildings/BuildingType.hpp"
#include "OpenSHC/Map/Units/States/UnitState.hpp"
#include "OpenSHC/Map/Units/UnitType.hpp"
#include "OpenSHC/Map/Units/UnitsState/LadderClimbFix.hpp"
#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_CurrentUnitSlotID.hpp"
#include "OpenSHC/Globals/DAT_LandscapeState.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_TerrainDefinedData.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_UnitPropertiesDefinedData.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

#include "core/Fixes.hpp"

namespace OpenSHC {
namespace Map {
    namespace Units {

        using OpenSHC::WindowsHelper::Enums::BOOLEnum;

#if OPENSHC_FIXES
        namespace {

            // WORKERS_JOBS_UNSTUCK: failed route searches in a row before a job worker gives up
            int const JOB_ROUTE_GIVE_UP = 5;

            // WORKERS_JOBS_UNSTUCK: per unit, the destination tile of the failed searches and their count
            int jobRouteFailedTile[2500]; // the length of UnitsState::units
            int jobRouteFailedCount[2500];

            // WORKERS_JOBS_UNSTUCK: the unit types with a job that walk between buildings
            bool isJobWorker(int unitType)
            {
                switch (unitType) {
                case UT_WOODCUTTER:
                case UT_FLETCHER:
                case UT_HUNTER:
                case UT_QUARRYMASON:
                case UT_QUARRYWORKER:
                case UT_QUARRYOX:
                case UT_PITCHMAN:
                case UT_WHEATFARMER:
                case UT_HOPSFARMER:
                case UT_APPLEFARMER:
                case UT_DAIRYFARMER:
                case UT_MILLER:
                case UT_BAKER:
                case UT_BREWER:
                case UT_POLETURNER:
                case UT_SMITH:
                case UT_ARMORER:
                case UT_TANNER:
                case UT_MINER:
                case UT_TRANSPORTMINER:
                case UT_PRIEST:
                case UT_HEALER:
                case UT_INNKEEPER:
                    return true;
                }
                return false;
            }

        }
#endif

        // FUNCTION: STRONGHOLDCRUSADER 0x00578C40
        BOOLEnum UnitsState::processUnitMove(int unitID, int speedCategory)
        {
            if (this->units[unitID].unitType != OpenSHC::Map::Units::UT_BURNINGMAN) {
                if (this->units[unitID].unitType == OpenSHC::Map::Units::UT_A_ASSASSIN
                    && (this->units[unitID].state.generic == OpenSHC::Map::Units::States::US_ASSASSIN_THROWING_HOOK
                        || this->units[unitID].state.generic
                            == OpenSHC::Map::Units::States::US_ASSASSIN_START_CLIMBING_DOWN
                        || this->units[unitID].state.generic == OpenSHC::Map::Units::States::US_ASSASSIN_CLIMBING_UP
                        || this->units[unitID].state.generic
                            == OpenSHC::Map::Units::States::US_ASSASSIN_CLIMBING_DOWN)) {
                    return FALSE;
                }
                if (this->units[unitID].dying != 0) {
                    return FALSE;
                }
            }
            if (this->units[unitID].tunnelerFinishedDigging == 5) {
                MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setupUnitSharingCurrentTilePosition, this)(
                    unitID);
                MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::commitPendingUnitPosition, this)(unitID);
                this->units[unitID].field_0x58 = 0;
                return FALSE;
            }
            if (this->units[unitID].tunnelerFinishedDigging != 4 && this->units[unitID].tunnelerFinishedDigging != 2) {
                this->units[unitID].movementRelated = 8;
                MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::updateMicroPosition, this)(unitID);
                if (this->units[unitID].climbDataID != 0
                    && !MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::updateClimbing, this)(unitID)) {
                    MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setDestinationForUnit, this)(
                        unitID, this->units[unitID].destinationX_2Unk, this->units[unitID].destinationY_2Unk, 0);
                    MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::changeDestinationByLeftover, this)(unitID);
                }
                return FALSE;
            }
            this->units[unitID].field_0x58 = 0;
            if (this->units[unitID].moveInstructionSpeedDelayTracker != 0) {
                --this->units[unitID].moveInstructionSpeedDelayTracker;
            }
            if (this->units[unitID].moveDelay > 1) {
                this->units[unitID].moveDelay -= 2;
            } else {
                this->units[unitID].moveDelay = 0;
            }
            speedCategory += this->units[unitID].field_0x3d2;
            for (int _step = 0; _step <= speedCategory; ++_step) {
                if (DAT_UnitsState::instance.units[DAT_CurrentUnitSlotID::instance].field_0x32d == 1) {
                    if (this->units[DAT_CurrentUnitSlotID::instance].field_0x37e <= 3
                        || this->units[DAT_CurrentUnitSlotID::instance].field_0x37e >= 12) {
                        continue;
                    }
                } else if (DAT_UnitsState::instance.units[DAT_CurrentUnitSlotID::instance].field_0x32d == 2) {
                    if (this->units[DAT_CurrentUnitSlotID::instance].field_0x37e <= 4) {
                        continue;
                    }
                    if (this->units[DAT_CurrentUnitSlotID::instance].field_0x37e >= 10) {
                        if (this->units[DAT_CurrentUnitSlotID::instance].field_0x37e >= 12) {
                            this->units[DAT_CurrentUnitSlotID::instance].field_0x37e = 3;
                        }
                        continue;
                    }
                }
                this->units[unitID].field_0xe8 = 0;
                ++this->units[unitID].movementRelated;
                if (this->units[unitID].movementRelated >= 8) {
                    short _pathIndex = this->units[unitID].currentIndexInPathPlan;
                    if (_pathIndex >= this->units[unitID].totalSizeOfPathPlan && this->units[unitID].field_0x3f4 == 0) {
                        this->units[unitID].movementCooldown = 0;
                        this->units[unitID].tunnelerFinishedDigging = 0;
                        this->units[unitID].movementRelated = 8;
#if OPENSHC_FIXES
                        if (OPENSHC_FIX_ACTIVE(LADDER_CLIMB)
                            && LadderClimbFix::destinations()[unitID].keepDestination) {
                            // Fix (ucp2-legacy/o_fix_ladderclimb): the end of the path at the ladder replaced the
                            // order's destination with the unit's position, so the unit stopped on top of the
                            // ladder -> keep the destination once after an order over a ladder or a climb.
                            LadderClimbFix::destinations()[unitID].keepDestination = false;
                            return FALSE;
                        }
#endif
                        this->units[unitID].destinationX_2Unk = this->units[unitID].x;
                        this->units[unitID].destinationY_2Unk = this->units[unitID].y;
                        return FALSE;
                    }
                    this->units[unitID].movementRelated = 0;
                    uint _direction = (char)this->units[unitID].pathPlanStart[_pathIndex / 2];
                    if ((_pathIndex & 1) != 0) {
                        _direction = (int)_direction >> 4;
                    } else {
                        _direction &= 0xf;
                    }
                    this->units[unitID].facingDirection = _direction;
                    if (this->units[unitID].field_0x3f4 == 0) {
                        this->units[unitID].currentIndexInPathPlan = _pathIndex + 1;
                    }
                    if (this->units[unitID].field_0x3d2 != 0) {
                        MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::saveUnitStateBeforeInterruption, this)(
                            unitID);
                        this->units[unitID].movementRelated = 8;
                        this->units[unitID].lookForEnemy = 0;
                        this->units[unitID].state.generic = OpenSHC::Map::Units::States::US_MELEE_ATTACK;
                        this->units[unitID].SA = 0;
                        this->units[unitID].animationCycleNumber = 0;
                        return FALSE;
                    }
                    if (this->units[unitID].moveRelatedFlag != 1) {
                        if (this->units[unitID].field_0x3f4 != 0
                            || !MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::doMoveFromTileToTile,
                                DAT_PathFindingState::ptr)(unitID, this->units[unitID].tile, this->units[unitID].y,
                                _direction, this->units[unitID].moveRelatedFlag, this->units[unitID].cannotClimb)) {
                            this->units[unitID].movementRelated = 8;
                            if (this->units[unitID].field_0x3f4 > 0) {
                                --this->units[unitID].field_0x3f4;
                                if (this->units[unitID].field_0x3f4 > 0) {
                                    return FALSE;
                                }
                            }
                            ++this->unknownInitially0_01;
                            int _destinationY = this->units[unitID].destinationYPosition;
                            int _destinationX = this->units[unitID].destinationXPosition;
                            /* an invalid destination keeps area 0 and is handled as an unreachable one */
                            int _currentArea = 0;
                            int _destinationArea = 0;
                            if (!MACRO_CALL_MEMBER(OpenSHC::Rendering::ViewportRenderState_Func::xyAreValid,
                                    DAT_ViewportRenderState::ptr)(_destinationX, _destinationY)) {
                                MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::
                                                      makeUnitStopWalkingByClearingPathProgressState,
                                    this)(unitID);
                            } else {
                                _currentArea = DAT_TileMapState::instance.PathConnectionLayer[this->units[unitID].tile];
                                _destinationArea = DAT_TileMapState::instance
                                                       .PathConnectionLayer[DAT_ViewportRenderState::instance
                                                                                .translationMatrix[_destinationY]
                                                                                .addXgetTile
                                                           + _destinationX];
                            }
                            if (_destinationArea == 0) {
                                if (this->units[unitID].unitType == OpenSHC::Map::Units::UT_LORD) {
                                    return FALSE;
                                }
                                if (this->units[unitID].isSelectable_OR_matchTime != 0) {
                                    return FALSE;
                                }
                                if (this->units[unitID].unitType == OpenSHC::Map::Units::UT_CAGEDOG) {
                                    MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::
                                                          makeUnitStopWalkingByClearingPathProgressState,
                                        this)(unitID);
                                    return FALSE;
                                }
                                if (this->units[unitID].state.generic != OpenSHC::Map::Units::States::US_DISAPPEAR) {
                                    this->units[unitID].state.generic = OpenSHC::Map::Units::States::US_DISAPPEAR;
                                    this->units[unitID].updateTickTracker = 0;
                                    return FALSE;
                                }
                            } else if (MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::
                                                             calculateCanPlayerUnitsNavigateToAreaFromArea,
                                           DAT_PathFindingState::ptr)(
                                           this->units[unitID].owner, _currentArea, _destinationArea, 0)
                                == 0) {
                                if (this->units[unitID].unitType == OpenSHC::Map::Units::UT_LORD) {
                                    return FALSE;
                                }
                                if (this->units[unitID].isSelectable_OR_matchTime != 0) {
                                    return FALSE;
                                }
                                if (this->units[unitID].unitType == OpenSHC::Map::Units::UT_CAGEDOG) {
                                    MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::
                                                          makeUnitStopWalkingByClearingPathProgressState,
                                        this)(unitID);
                                    return FALSE;
                                }
                                if (this->units[unitID].state.generic != OpenSHC::Map::Units::States::US_DISAPPEAR) {
                                    this->units[unitID].state.generic = OpenSHC::Map::Units::States::US_DISAPPEAR;
                                    this->units[unitID].updateTickTracker = 0;
                                    return FALSE;
                                }
                            }
                            if (!MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setDestinationForUnit,
                                    DAT_UnitsState::ptr)(DAT_CurrentUnitSlotID::instance,
                                    this->units[unitID].destinationXPosition, this->units[unitID].destinationYPosition,
                                    0)) {
#if OPENSHC_FIXES
                                if (OPENSHC_FIX_ACTIVE(WORKERS_JOBS_UNSTUCK)
                                    && isJobWorker((unsigned short)this->units[unitID].unitType)
                                    && this->units[unitID].state.generic != States::US_UNKNOWN_121) {
                                    // Fix (smarter-pathing/workersJobsUnstuck): the area test above can say
                                    // "reachable" while the route search keeps failing, and the worker retries every
                                    // 40 ticks for ever -> after JOB_ROUTE_GIVE_UP failures in a row to the same
                                    // destination it fades out like a worker that cannot reach its work, and the
                                    // building takes on a new one. Workers on a break (state 121) are left to
                                    // WORKERS_UNSTUCK.
                                    if (this->units[unitID].destinationTilePosition != jobRouteFailedTile[unitID]) {
                                        jobRouteFailedTile[unitID] = this->units[unitID].destinationTilePosition;
                                        jobRouteFailedCount[unitID] = 0;
                                    }
                                    ++jobRouteFailedCount[unitID];
                                    if (jobRouteFailedCount[unitID] >= JOB_ROUTE_GIVE_UP) {
                                        jobRouteFailedCount[unitID] = 0;
                                        jobRouteFailedTile[unitID] = 0;
                                        this->units[unitID].state.generic = States::US_DISAPPEAR;
                                        this->units[unitID].updateTickTracker = 0;
                                    }
                                }
#endif
                                this->units[unitID].field_0x3f4 = 40;
                                return FALSE;
                            }
                            MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::changeDestinationByLeftover, this)(
                                unitID);
                            return FALSE;
                        }
                        MACRO_CALL_MEMBER(OpenSHC::Map::LandscapeState_Func::spawnCrowFromNearbyTree,
                            DAT_LandscapeState::ptr)(unitID);
                    }
                    this->units[unitID].currentTilePosition_2Unk = this->units[unitID].tile;
                    this->units[unitID].nextTileUnk
                        = DAT_TileMapState::instance.directionTranslationMatrix[this->units[unitID].y][_direction]
                        + this->units[unitID].tile;
                    this->units[unitID].mimicCurrentXPosition
                        = DAT_TerrainDefinedData::instance.clockwiseCardinalTranslationMatrix[_direction].short_.xOffset
                        + this->units[unitID].x;
                    this->units[unitID].mimicCurrentYPosition
                        = DAT_TerrainDefinedData::instance.clockwiseCardinalTranslationMatrix[_direction].short_.yOffset
                        + this->units[unitID].y;
                    this->units[unitID].microXPosition = this->units[unitID].x * 8 + 4;
                    this->units[unitID].microYPosition = this->units[unitID].y * 8 + 4;
                } else if (this->units[unitID].movementRelated
                    >= DAT_UnitPropertiesDefinedData::instance.field_0x119cc[this->units[unitID].facingDirection]) {
                    this->units[unitID].field_0xe8 = 1;
                }
                MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setupUnitSharingCurrentTilePosition, this)(
                    unitID);
                switch (this->units[unitID].facingDirection) {
                case 0:
                    --this->units[unitID].microYPosition;
                    break;
                case 1:
                    --this->units[unitID].microYPosition;
                case 2:
                    ++this->units[unitID].microXPosition;
                    break;
                case 3:
                    ++this->units[unitID].microYPosition;
                    ++this->units[unitID].microXPosition;
                    break;
                case 4:
                    ++this->units[unitID].microYPosition;
                    break;
                case 5:
                    ++this->units[unitID].microYPosition;
                case 6:
                    --this->units[unitID].microXPosition;
                    break;
                case 7:
                    --this->units[unitID].microYPosition;
                    --this->units[unitID].microXPosition;
                }
                MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::commitPendingUnitPosition, this)(unitID);
                if (this->units[unitID].field_0xe8) {
                    MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::updateMicroPosition, this)(unitID);
                    MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::processDamageFromKillingPit,
                        DAT_BuildingsState::ptr)(unitID);
                    int const _buildingID
                        = DAT_TileMapState::instance.BuildingLayer[DAT_UnitsState::instance.units[unitID].tile];
                    if (_buildingID != 0) {
                        int const _buildingType = DAT_BuildingsState::instance.buildings[_buildingID].buildingType;
                        if (_buildingType == OpenSHC::Map::Buildings::BT_TOWER1
                            || _buildingType == OpenSHC::Map::Buildings::BT_TOWER4) {
                            DAT_BuildingsState::instance.buildings[_buildingID].hasUnitsOntop = 1;
                            DAT_BuildingsState::instance.buildings[_buildingID].tileScanCountdown = 100;
                        }
                    }
                } else {
                    MACRO_CALL_MEMBER(
                        OpenSHC::Map::Units::UnitsState_Func::
                            adjustUnitMapOrientationRelatedPositionBasedOnMapOrientationCorrectedFacingDirection,
                        this)(unitID);
                }
                this->units[unitID].field_0xe8 = 0;
                MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::updateUnitFadeAndVisibilityNearStructures,
                    DAT_UnitsState::ptr)(unitID);
            }
            return TRUE;
        }

    }
}
}
