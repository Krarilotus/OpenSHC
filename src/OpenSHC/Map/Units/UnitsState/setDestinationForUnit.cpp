#include "../UnitsState.func.hpp"

#include "OpenSHC/IO/LowLevelMemory.func.hpp"
#include "OpenSHC/Map/Navigation/PathFindingState.func.hpp"
#include "OpenSHC/Map/LogicHelpers/Logic1.hpp"
#include "OpenSHC/Map/MapConstants.hpp"
#include "OpenSHC/Map/Units/UnitType.hpp"
#include "OpenSHC/Map/Units/UnitsState/LadderClimbFix.hpp"
#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"

#include "OpenSHC/Globals/DAT_LowLevelMemory.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_UnitPropertiesDefinedData.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

#include "core/Fixes.hpp"

#if OPENSHC_FIXES
#include "OpenSHC/Map/Buildings/BuildingsState.func.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#endif

namespace OpenSHC {
namespace Map {
    namespace Units {

        using OpenSHC::WindowsHelper::Enums::BOOLEnum;

#if OPENSHC_FIXES
        // ASSASSINS_RESUME: per unit, whether its current order was given with the assassin climb flag
        static bool assassinClimbOrders[2500]; // the length of UnitsState::units
#endif

#if OPENSHC_FIXES
        namespace {

            // DOORS_UNSTUCK: the next call of setDestinationForUnit is the plain route search of the wrapper
            bool doorWrapperSearch = false;
            // DOORS_UNSTUCK: a door is being walked round, every route search in between is a plain one
            bool doorWalkRunning = false;
            // DOORS_UNSTUCK: per building, the tick its door was last walked round
            uint doorWalkTick[2000]; // the length of BuildingsState::buildings
            // DOORS_UNSTUCK: a building's door is walked round at most every this many ticks (5 s)
            uint const DOOR_WALK_RETRY_TICKS = 200;
            // DOORS_UNSTUCK: door positions tried at most in one walk
            int const DOOR_WALK_MAX_TRIES = 64;

            // DOORS_UNSTUCK: the unit types tied to a building that come out of its door
            bool comesOutOfBuildingDoor(int unitType)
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
                case UT_DRUNK:
                case UT_INNKEEPER:
                case UT_TRADER:
                case UT_FIREFIGHTER:
                case UT_JESTER:
                case UT_MOTHER:
                case UT_CHILD:
                case UT_JUGGLER:
                case UT_FIREEATER:
                    return true;
                }
                return false;
            }

            // DOORS_UNSTUCK: a unit standing on the door of the building it belongs to found no route to (x, y).
            // Walk the door clockwise round the building with the game's door search (started one step further each
            // time), skipping doors in the area of the last one tried, put the unit on each new door and search
            // again. The first door that works stays; otherwise door and unit go back. Returns the search result.
            BOOLEnum walkWorkplaceDoor(UnitsState* unitsState, int unitID, uint x, uint y)
            {
                if (unitID <= 0 || !comesOutOfBuildingDoor(unitsState->units[unitID].unitType)) {
                    return FALSE;
                }
                int const buildingID = unitsState->units[unitID].workplaceBuildingID_1;
                if (buildingID <= 0 || buildingID >= 2000) {
                    return FALSE;
                }
                Buildings::Building& building = DAT_BuildingsState::instance.buildings[buildingID];
                if (building.logicalState == 0) {
                    return FALSE;
                }
                if (unitsState->units[unitID].workplaceBuildingUID != 0) {
                    if (unitsState->units[unitID].workplaceBuildingUID != building.uid) {
                        return FALSE;
                    }
                } else if (unitsState->units[unitID].owner != building.owner) {
                    return FALSE;
                }
                if (unitsState->units[unitID].x != building.buildingEntryX
                    || unitsState->units[unitID].y != building.buildingEntryY) {
                    return FALSE;
                }
                uint const now = DAT_GameState::instance.mapAndTime.totalGameTicksUnk;
                if (now - doorWalkTick[buildingID] < DOOR_WALK_RETRY_TICKS) {
                    return FALSE;
                }
                doorWalkTick[buildingID] = now;

                int const doorX = building.buildingEntryX;
                int const doorY = building.buildingEntryY;
                short const doorAttempt = building.entranceAttemptTileIndex;
                int const doorTile = DAT_ViewportRenderState::instance.translationMatrix[doorY].addXgetTile + doorX;
                int lastX = doorX;
                int lastY = doorY;
                int lastArea = (short)DAT_TileMapState::instance.PathConnectionLayer[doorTile];
                bool moved = false;
                doorWalkRunning = true;
                for (int tries = 1; tries <= DOOR_WALK_MAX_TRIES; ++tries) {
                    ++building.entranceAttemptTileIndex;
                    if (MACRO_CALL_MEMBER(
                            OpenSHC::Map::Buildings::BuildingsState_Func::determineBuildingEntranceFromKeepArea,
                            DAT_BuildingsState::ptr)(buildingID, 0, FALSE)
                        == Buildings::Enums::BESR_NOT_FOUND) {
                        break;
                    }
                    int const newX = building.buildingEntryX;
                    int const newY = building.buildingEntryY;
                    if (newX == doorX && newY == doorY) {
                        break; // once round the building
                    }
                    if (newX == lastX && newY == lastY) {
                        continue;
                    }
                    lastX = newX;
                    lastY = newY;
                    int const tile = DAT_ViewportRenderState::instance.translationMatrix[newY].addXgetTile + newX;
                    int const area = (short)DAT_TileMapState::instance.PathConnectionLayer[tile];
                    if (area == lastArea) {
                        continue;
                    }
                    lastArea = area;
                    MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setPositionOfUnit, unitsState)(
                        unitID, newX, newY, DAT_TileMapState::instance.HeightLayer[tile]);
                    moved = true;
                    BOOLEnum const result = unitsState->setDestinationForUnit(unitID, x, y, 0);
                    if (result != FALSE) {
                        doorWalkRunning = false;
                        return result;
                    }
                }
                building.buildingEntryX = doorX;
                building.buildingEntryY = doorY;
                building.entranceAttemptTileIndex = doorAttempt;
                if (moved) {
                    MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setPositionOfUnit, unitsState)(
                        unitID, doorX, doorY, DAT_TileMapState::instance.HeightLayer[doorTile]);
                }
                doorWalkRunning = false;
                return FALSE;
            }

        }
#endif

        // FUNCTION: STRONGHOLDCRUSADER 0x0053D3D0
        BOOLEnum UnitsState::setDestinationForUnit(int unitID, uint x, uint y, int reusePathingInfo)
        {
#if OPENSHC_FIXES
            // DOORS_STORAGE turns this on too: a worker who cannot reach the granary or armoury from his workshop
            // gets his workshop door moved
            if ((OPENSHC_FIX_ACTIVE(DOORS_UNSTUCK) || OPENSHC_FIX_ACTIVE(DOORS_STORAGE)) && !doorWalkRunning) {
                if (doorWrapperSearch) {
                    doorWrapperSearch = false; // this call is the plain search of the wrapper below
                } else {
                    // Fix (smarter-buildings/doors.unstuck): a worker whose workplace door is blocked finds no route
                    // and tries again for ever -> when a normal search fails for a worker standing on that door, try
                    // the other door positions round the building.
                    doorWrapperSearch = true;
                    BOOLEnum const result = this->setDestinationForUnit(unitID, x, y, reusePathingInfo);
                    if (result != FALSE || reusePathingInfo != 0) {
                        return result;
                    }
                    return walkWorkplaceDoor(this, unitID, x, y);
                }
            }
#endif
            // check by unit type
            int _ableToClimbTowers
                = DAT_UnitPropertiesDefinedData::instance.ABLE_TO_CLIMB_TOWERS[this->units[unitID].unitType];
            // a flag, not the whole test in the if (inline, the exit moves out of line and loses the match)
            bool const _onMap = x <= MC_MAP_XY_LIMIT_INCLUSIVE && y <= MC_MAP_XY_LIMIT_INCLUSIVE
                && DAT_ViewportRenderState::instance.DAT_BinaryTileMap400x400[y * MC_MAP_XY_LIMIT + x] != 0;
            if (!_onMap) {
                DAT_PathFindingState::instance.allAssassinsUnk = 0;
                return FALSE;
            }
            MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::teleportUnitToUnitXAndY, this)(unitID);
            if (MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::unitIsInMoat, this)(unitID)) {
                DAT_PathFindingState::instance.climbIsIllegal = 1;
            }
            int _unitX = this->units[unitID].x;
            this->units[unitID].climbDataID = 0;
#if OPENSHC_FIXES
            if (OPENSHC_FIX_ACTIVE(ASSASSINS_RESUME) && this->units[unitID].unitType == UT_A_ASSASSIN
                && reusePathingInfo == 0) {
                // Fix (smarter-pathing/assassinsResume): the climb flag is set only where the order is given, so a
                // later search for the same order (after a fight, or when the way is blocked) to a target up on a
                // wall fails and the assassin stops -> remember per unit whether its order came with the flag and
                // set it again for a search to the same destination.
                if (DAT_PathFindingState::instance.allAssassinsUnk != 0) {
                    assassinClimbOrders[unitID] = true;
                } else if ((short)x != this->units[unitID].destinationX_2Unk
                    || (short)y != this->units[unitID].destinationY_2Unk) {
                    assassinClimbOrders[unitID] = false;
                } else if (assassinClimbOrders[unitID]) {
                    DAT_PathFindingState::instance.allAssassinsUnk = 1;
                }
            }
#endif
            this->units[unitID].destinationX_2Unk = x;
            this->units[unitID].destinationY_2Unk = y;
            this->units[unitID].field_0x3f4 = 0;
            if (_unitX == x && this->units[unitID].y == y) {
                this->units[unitID].destinationYPosition = y;
                this->units[unitID].totalSizeOfPathPlan = 0;
                this->units[unitID].tunnelerFinishedDigging = 0;
                this->units[unitID].currentIndexInPathPlan = 0;
                this->units[unitID].destinationXPosition = x;
                this->units[unitID].destinationTilePosition
                    = (short)x + DAT_ViewportRenderState::instance.translationMatrix[(short)y].addXgetTile;
                this->units[unitID].ladderExitXPosition = this->units[unitID].x;
                this->units[unitID].ladderExitYPosition = this->units[unitID].y;
                this->units[unitID].previousTilePosition
                    = DAT_ViewportRenderState::instance.translationMatrix[this->units[unitID].y].addXgetTile + _unitX;
                DAT_PathFindingState::instance.climbIsIllegal = 0;
                DAT_PathFindingState::instance.allAssassinsUnk = 0;
                return TRUE;
            }
            dword _fromArea
                = DAT_TileMapState::instance.PathConnectionLayer
                      [DAT_ViewportRenderState::instance.translationMatrix[this->units[unitID].y].addXgetTile + _unitX];
            int _destinationTile = DAT_ViewportRenderState::instance.translationMatrix[y].addXgetTile + x;
            dword _toArea = DAT_TileMapState::instance.PathConnectionLayer[_destinationTile];
            if ((DAT_TileMapState::instance.LogicLayer[_destinationTile]
                    & (LogicHelpers::L_BORDER | LogicHelpers::L_BORDER_EDGE))
                != 0) {
                DAT_PathFindingState::instance.allAssassinsUnk = 0;
                return FALSE;
            }
            this->units[unitID].field_0x2a8 = _toArea;
            if (_ableToClimbTowers == 0
                && (DAT_TileMapState::instance.LogicLayer[_destinationTile]
                       & (LogicHelpers::L_WALL_OR_GATEHOUSE | LogicHelpers::L_KEEP_NON_MANOR_HOUSE))
                    != 0) {
                DAT_PathFindingState::instance.allAssassinsUnk = 0;
                return FALSE;
            }
            if (_fromArea != _toArea) {
                if (DAT_PathFindingState::instance.climbIsIllegal != 0) {
                    _fromArea = MACRO_CALL_MEMBER(
                        OpenSHC::Map::Navigation::PathFindingState_Func::canNavigateFunctionReturnsArea,
                        DAT_PathFindingState::ptr)(
                        this->units[unitID].owner, _toArea, this->units[unitID].x, this->units[unitID].y);
                    if (_fromArea != _toArea) {
                        this->units[unitID].field_0x2a8
                            = MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::
                                                    calculateCanPlayerUnitsNavigateToAreaFromArea,
                                DAT_PathFindingState::ptr)(
                                this->units[unitID].owner, _fromArea, _toArea, this->units[unitID].unitCanClimb);
                        if (this->units[unitID].field_0x2a8 == 0) {
                            DAT_PathFindingState::instance.climbIsIllegal = 0;
                            DAT_PathFindingState::instance.allAssassinsUnk = 0;
                            this->units[unitID].movementCooldown = 0;
                            MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::despawnUnreachableUnit, this)(
                                unitID);
                            return FALSE;
                        }
                        this->units[unitID].climbDataID = MACRO_CALL_MEMBER(
                            OpenSHC::Map::Navigation::PathFindingState_Func::setClimbBasedOnClosestClimbData,
                            DAT_PathFindingState::ptr)(unitID, _fromArea, this->units[unitID].field_0x2a8);
                        // the no-climb exit as the else (written first, the shared despawn exit moves to the end)
                        if (this->units[unitID].climbDataID != 0) {
                            int const _registerResult = MACRO_CALL_MEMBER(
                                OpenSHC::Map::Navigation::PathFindingState_Func::registerUnitOnClimbData,
                                DAT_PathFindingState::ptr)(this->units[unitID].climbDataID, unitID);
                            if (_registerResult == 1) {
                                // walk to the climb first
                                x = DAT_PathFindingState::instance.climbX;
                                y = DAT_PathFindingState::instance.climbY;
                            } else if (_registerResult == -1) {
                                DAT_PathFindingState::instance.climbIsIllegal = 0;
                                DAT_PathFindingState::instance.allAssassinsUnk = 0;
                                this->units[unitID].movementCooldown = 0;
                                MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::despawnUnreachableUnit, this)(
                                    unitID);
                                return FALSE;
                            }
                        } else {
                            DAT_PathFindingState::instance.climbIsIllegal = 0;
                            DAT_PathFindingState::instance.allAssassinsUnk = 0;
                            this->units[unitID].movementCooldown = 0;
                            MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::despawnUnreachableUnit, this)(
                                unitID);
                            return FALSE;
                        }
                    }
                } else if (DAT_PathFindingState::instance.allAssassinsUnk == 0 && reusePathingInfo == 0) {
#if OPENSHC_FIXES
                    if (OPENSHC_FIX_ACTIVE(LADDER_CLIMB)) {
                        // Fix (ucp2-legacy/o_fix_ladderclimb): the order's destination is overwritten on the way
                        // (by the end of the path at the ladder, by a new search to the ladder), so after the
                        // climb the unit is sent to the ladder instead of on -> remember it for exitLadder and
                        // unitClimbing, and keep it through the next end of a path (processUnitMove).
                        LadderClimbFix::Destination& _saved = LadderClimbFix::destinations()[unitID];
                        _saved.x = x;
                        _saved.y = y;
                        _saved.keepDestination = true;
                    }
#endif
                    this->units[unitID].field_0x2a8 = MACRO_CALL_MEMBER(
                        OpenSHC::Map::Navigation::PathFindingState_Func::calculateCanPlayerUnitsNavigateToAreaFromArea,
                        DAT_PathFindingState::ptr)(
                        this->units[unitID].owner, _fromArea, _toArea, this->units[unitID].unitCanClimb);
                    if (this->units[unitID].field_0x2a8 == 0) {
                        DAT_PathFindingState::instance.climbIsIllegal = 0;
                        DAT_PathFindingState::instance.allAssassinsUnk = 0;
                        this->units[unitID].movementCooldown = 0;
                        MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::despawnUnreachableUnit, this)(unitID);
                        return FALSE;
                    }
                    this->units[unitID].climbDataID = MACRO_CALL_MEMBER(
                        OpenSHC::Map::Navigation::PathFindingState_Func::setClimbBasedOnClosestClimbData,
                        DAT_PathFindingState::ptr)(unitID, _fromArea, this->units[unitID].field_0x2a8);
                    // the no-climb exit as the else (written first, the shared despawn exit moves to the end)
                    if (this->units[unitID].climbDataID != 0) {
                        int const _registerResult = MACRO_CALL_MEMBER(
                            OpenSHC::Map::Navigation::PathFindingState_Func::registerUnitOnClimbData,
                            DAT_PathFindingState::ptr)(this->units[unitID].climbDataID, unitID);
                        if (_registerResult == 1) {
                            // walk to the climb first
                            x = DAT_PathFindingState::instance.climbX;
                            y = DAT_PathFindingState::instance.climbY;
                        } else if (_registerResult == -1) {
                            DAT_PathFindingState::instance.climbIsIllegal = 0;
                            DAT_PathFindingState::instance.allAssassinsUnk = 0;
                            this->units[unitID].movementCooldown = 0;
                            MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::despawnUnreachableUnit, this)(
                                unitID);
                            return FALSE;
                        }
                    } else {
                        DAT_PathFindingState::instance.climbIsIllegal = 0;
                        DAT_PathFindingState::instance.allAssassinsUnk = 0;
                        this->units[unitID].movementCooldown = 0;
                        MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::despawnUnreachableUnit, this)(unitID);
                        return FALSE;
                    }
                }
            }
            MACRO_CALL_MEMBER(OpenSHC::IO::LowLevelMemory_Func::copyData, DAT_LowLevelMemory::ptr)(
                sizeof(Unit), &this->units[unitID], this->units);
            MACRO_CALL_MEMBER(OpenSHC::IO::LowLevelMemory_Func::fillMemory_ByteValue, DAT_LowLevelMemory::ptr)(
                sizeof(this->units[unitID].pathPlanStart), '\0', this->units[unitID].pathPlanStart);
            MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::bindPathPlanToAlgorithmStateAndReset,
                DAT_PathFindingState::ptr)(this->units[unitID].pathPlanStart);
            DAT_PathFindingState::instance.unitX = this->units[unitID].x;
            DAT_PathFindingState::instance.unitY = this->units[unitID].y;
            DAT_PathFindingState::instance.destinationX = x;
            DAT_PathFindingState::instance.destinationY = y;
            if (this->units[unitID].isSelectable_OR_matchTime == 0) {
                DAT_PathFindingState::instance.notAllAssassinsUnk = 1;
            }
            if (this->units[unitID].field_0x90 != 0) {
                DAT_PathFindingState::instance.notAllAssassinsUnk = 1;
            }
            int _pathPlanSize;
            if (reusePathingInfo != 0) {
                _pathPlanSize
                    = MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::retraceAndCommitPathPlan,
                        DAT_PathFindingState::ptr)();
            } else {
                _pathPlanSize = MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::doPathfinding,
                    DAT_PathFindingState::ptr)(this->units[unitID].owner, _ableToClimbTowers);
            }
            DAT_PathFindingState::instance.notAllAssassinsUnk = 0;
            // the success path first (with the early exit first, its despawn exit is a copy, not the shared one)
            if (_pathPlanSize > 0) {
                this->units[unitID].totalSizeOfPathPlan = _pathPlanSize;
                this->units[unitID].tunnelerFinishedDigging = 2;
                this->units[unitID].currentIndexInPathPlan = 0;
                this->units[unitID].destinationXPosition = x;
                this->units[unitID].destinationYPosition = y;
                this->units[unitID].destinationTilePosition
                    = (short)x + DAT_ViewportRenderState::instance.translationMatrix[(short)y].addXgetTile;
                this->units[unitID].ladderExitXPosition = this->units[unitID].x;
                this->units[unitID].ladderExitYPosition = this->units[unitID].y;
                this->units[unitID].previousTilePosition = this->units[unitID].x
                    + DAT_ViewportRenderState::instance.translationMatrix[this->units[unitID].y].addXgetTile;
                this->units[unitID].cannotClimb = DAT_PathFindingState::instance.climbIsIllegal != 0;
                DAT_PathFindingState::instance.climbIsIllegal = 0;
                DAT_PathFindingState::instance.allAssassinsUnk = 0;
                return TRUE;
            }
            DAT_PathFindingState::instance.climbIsIllegal = 0;
            DAT_PathFindingState::instance.allAssassinsUnk = 0;
            this->units[unitID].movementCooldown = 0;
            MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::despawnUnreachableUnit, this)(unitID);
            return FALSE;
        }

    }
}
}
