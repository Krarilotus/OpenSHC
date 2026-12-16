#include "../Units.func.hpp"

#include "OpenSHC/Audio/SFX/SFXState.func.hpp"
#include "OpenSHC/Game/GameStateStructures.func.hpp"
#include "OpenSHC/Map/Buildings/BuildingsState.func.hpp"
#include "OpenSHC/Map/Entities/EntityState.func.hpp"
#include "OpenSHC/Map/Navigation/DirectionAlgorithmState.func.hpp"
#include "OpenSHC/Map/Units/UnitsState.func.hpp"
#include "OpenSHC/DE/SHCDE/eSFX.hpp"
#include "OpenSHC/Game/GameMode.hpp"
#include "OpenSHC/Game/Resources/ResourceType.hpp"
#include "OpenSHC/Map/Entities/EntityType.hpp"
#include "OpenSHC/Map/Units/Pathfinding/DestinationNeededEnum.hpp"
#include "OpenSHC/Map/Units/States/UnitState.hpp"
#include "OpenSHC/Map/Units/States/UnitState_Hunter.hpp"
#include "OpenSHC/Map/Units/UnitInstructionType.hpp"
#include "OpenSHC/Map/Units/UnitLogicState.hpp"
#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_CurrentUnitSlotID.hpp"
#include "OpenSHC/Globals/DAT_DirectionAlgorithmState.hpp"
#include "OpenSHC/Globals/DAT_EntityState.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_SFXState.hpp"
#include "OpenSHC/Globals/DAT_UnitHasBecomeIdle.hpp"
#include "OpenSHC/Globals/DAT_UnitPropertiesDefinedData.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"

namespace OpenSHC {
namespace Map {

    // FUNCTION: STRONGHOLDCRUSADER 0x0054F860
    void Units::UpdateHunter()
    {
        int const huntersPost = DAT_UnitsState.units[DAT_CurrentUnitSlotID].workplaceBuildingID_1;
        DAT_UnitsState.units[DAT_CurrentUnitSlotID].stateBasedSpeed = 0;
        DAT_UnitsState.units[DAT_CurrentUnitSlotID].unitTypeSpecificRestingState
            = OpenSHC::Map::Units::States::USH_RESTING_7;
        OpenSHC::Map::Units::States::UnitState_HunterShort const state
            = DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter;
        // one else-if chain whose arms fall out: a return closing each state loses the match
        if (state == OpenSHC::Map::Units::States::USH_WAITING_0) {
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber = 657;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 0;
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].isDisappearingUnk != 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].disappearFadeAlphaCountdown--;
                if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].disappearFadeAlphaCountdown >= 0) {
                    return;
                }
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].disappearFadeAlphaCountdown = 0;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].isDisappearingUnk = 0;
                return;
            }
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].goToRallyPoint != 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].goToRallyPoint = 0;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                    = OpenSHC::Map::Units::States::USH_GOING_TO_WORKPLACE;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded
                    = OpenSHC::Map::Units::Pathfinding::DNE_UNKNOWN_2;
                return;
            }
            if (DAT_BuildingsState.buildings[huntersPost].resources[OpenSHC::Game::Resources::RT_MEAT] != 0) {
                // there is meat to bring to the granary
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                    = OpenSHC::Map::Units::States::USH_AWAITING_STORE_SPACE;
                MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::addResourceToStockpile,
                    (&DAT_BuildingsState))(huntersPost, DAT_BuildingsState.buildings[huntersPost].uid,
                    OpenSHC::Game::Resources::RT_MEAT, -6, 0, 1);
                return;
            }
            int const deer = MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::findNearestShootableDeer,
                (&DAT_UnitsState))(DAT_CurrentUnitSlotID);
            if (DAT_UnitsState.units[DAT_BuildingsState.buildings[huntersPost].workerID[1]].uid
                != DAT_BuildingsState.buildings[huntersPost].workerUID[1]) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                    = OpenSHC::Map::Units::States::USH_RESTING_7;
                return;
            }
            if (deer != 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                    .targetedUnitID__OR__engineerMannedSiegeEngineRef = (short)deer;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                    .targetedUnitUIDUnk_OR_someAppearTileUnk_OR_buildingUID_OR_pitchDitchUID_OR_entityUID
                    = DAT_UnitsState.units[deer].uid;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].woodcutterTreeUID
                    = DAT_UnitsState.units[deer].uid;
                if (MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setDestinationForUnit, (&DAT_UnitsState))(
                        DAT_CurrentUnitSlotID, DAT_UnitsState.units[deer].x,
                        DAT_UnitsState.units[deer].y, 0)) {
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                        = OpenSHC::Map::Units::States::USH_HUNTING_1;
                    return;
                }
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                    = OpenSHC::Map::Units::States::USH_RESTING_7;
                return;
            }
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].closestEnemyMicroDistance > 400) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                    = OpenSHC::Map::Units::States::USH_RESTING_7;
                return;
            }
            if (DAT_GameSynchronyState.currentGameMode == OpenSHC::Game::GM_SOLITARY
                && MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::acquireShootTarget, (&DAT_UnitsState))(
                    DAT_CurrentUnitSlotID)
                && DAT_UnitsState.units[DAT_CurrentUnitSlotID].unknownCountdown_0x402 == 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                    = OpenSHC::Map::Units::States::USH_STALKING_AND_FIGHTING;
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                = OpenSHC::Map::Units::States::USH_WAITING_8;
        } else if (state == OpenSHC::Map::Units::States::USH_HUNTING_1) {
            // chasing the deer
            MACRO_CALL(OpenSHC::Map::Units_Func::IncrementAndOptionalUpdateAVValueRelated)(
                DAT_CurrentUnitSlotID, FALSE);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 16;
            int const deer = DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                                 .targetedUnitID__OR__engineerMannedSiegeEngineRef;
            if (DAT_UnitsState.units[deer].uid
                != DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                    .targetedUnitUIDUnk_OR_someAppearTileUnk_OR_buildingUID_OR_pitchDitchUID_OR_entityUID) {
                if (MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::findNearestShootableDeer,
                        (&DAT_UnitsState))(DAT_CurrentUnitSlotID)
                    != 0) {
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                        = OpenSHC::Map::Units::States::USH_WAITING_0;
                    return;
                }
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                    = OpenSHC::Map::Units::States::USH_GOING_TO_WORKPLACE;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded
                    = OpenSHC::Map::Units::Pathfinding::DNE_DESTINATION_NEEDED;
                return;
            }
            int const distance
                = MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::DirectionAlgorithmState_Func::setAxisBasedDistanceResult,
                    (&DAT_DirectionAlgorithmState))(DAT_UnitsState.units[DAT_CurrentUnitSlotID].x,
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].y,
                    DAT_UnitsState.units[deer].x, DAT_UnitsState.units[deer].y);
            MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::DirectionAlgorithmState_Func::setAxisBasedDistanceResult,
                (&DAT_DirectionAlgorithmState))(
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].microXPosition,
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].microYPosition,
                DAT_UnitsState.units[deer].microXPosition,
                DAT_UnitsState.units[deer].microYPosition);
            if (DAT_DirectionAlgorithmState.distanceHigh <= 20) {
                if (MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::findNearestShootableDeer,
                        (&DAT_UnitsState))(DAT_CurrentUnitSlotID)
                    != 0) {
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                        = OpenSHC::Map::Units::States::USH_WAITING_0;
                    return;
                }
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                    = OpenSHC::Map::Units::States::USH_GOING_TO_WORKPLACE;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded
                    = OpenSHC::Map::Units::Pathfinding::DNE_DESTINATION_NEEDED;
                return;
            }
            if (distance > 30
                && MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::hasUnitReachedDestination,
                    (&DAT_UnitsState))(DAT_CurrentUnitSlotID)) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                    = OpenSHC::Map::Units::States::USH_WAITING_0;
                return;
            }
            // slows down to a sneak as he gets closer (a larger movementSpeed is slower)
            if (distance > 40) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 1;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].movementSpeed = 1;
                return;
            }
            if (distance > 36) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 129;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].movementSpeed = 2;
                return;
            }
            if (distance > 34) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 129;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].movementSpeed = 3;
                return;
            }
            if (distance > 32) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 129;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].movementSpeed = 4;
                return;
            }
            if (distance > 30) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 129;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].movementSpeed = 6;
                return;
            }
            if (distance > 28) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 129;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].movementSpeed = 8;
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 129;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].movementSpeed = 10;
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].movementRelated != 0
                && DAT_UnitsState.units[DAT_CurrentUnitSlotID].tunnelerFinishedDigging == 2) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetingType
                = OpenSHC::Map::Units::UIT_UNIT_ATTACK_UNIT;
            if (MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::acquireShootTarget, (&DAT_UnitsState))(
                    DAT_CurrentUnitSlotID)
                && DAT_UnitsState.units[DAT_CurrentUnitSlotID].unknownCountdown_0x402 == 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                    = OpenSHC::Map::Units::States::USH_STALKING_AND_FIGHTING;
                MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::makeUnitStopWalkingByClearingPathProgressState,
                    (&DAT_UnitsState))(DAT_CurrentUnitSlotID);
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                = OpenSHC::Map::Units::States::USH_GOING_TO_WORKPLACE;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded
                = OpenSHC::Map::Units::Pathfinding::DNE_DESTINATION_NEEDED;
        } else if (state == OpenSHC::Map::Units::States::USH_STALKING_AND_FIGHTING) {
            // aiming
            MACRO_CALL(OpenSHC::Map::Units_Func::IncrementAndOptionalUpdateAVValueRelated)(
                DAT_CurrentUnitSlotID, FALSE);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 16;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 129;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].movementSpeed = 10;
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].tunnelerFinishedDigging != 0) {
                return;
            }
            if (MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setUnitFacingDirectionTowardsTarget,
                    (&DAT_UnitsState))(DAT_CurrentUnitSlotID,
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].shootTargetedUnit)) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                = OpenSHC::Map::Units::States::USH_HUNTING_AND_FIGHTING;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber = 0;
        } else if (state == OpenSHC::Map::Units::States::USH_HUNTING_AND_FIGHTING) {
            // shooting
            MACRO_CALL(OpenSHC::Map::Units_Func::IncrementAndOptionalUpdateAVValueRelated)(
                DAT_CurrentUnitSlotID, FALSE);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSpeed = 2;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.field_0x3d2c
                      [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame > 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber
                    = DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                          .facingDirectionMapOrientationCorrected
                    + 769 + DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame * 8;
            }
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame == 22
                && DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                    .animationCycleNumberHasJustIncremented) {
                int const target = DAT_UnitsState.units[DAT_CurrentUnitSlotID].shootTargetedUnit;
                BOOLEnum arrowFired = FALSE;
                if (target > 0) {
                    int const flightTime = MACRO_CALL_MEMBER(
                        OpenSHC::Map::Entities::EntityState_Func::arrowShootingRelated, (&DAT_EntityState))(
                        DAT_UnitsState.units[DAT_CurrentUnitSlotID].microXPosition,
                        DAT_UnitsState.units[DAT_CurrentUnitSlotID].microYPosition,
                        DAT_UnitsState.units[DAT_CurrentUnitSlotID].terrainOrClimbHeight + 30
                            + DAT_UnitsState.units[DAT_CurrentUnitSlotID].buildingHeight,
                        DAT_UnitsState.units[target].microXPosition,
                        DAT_UnitsState.units[target].microYPosition,
                        DAT_UnitsState.units[target].terrainOrClimbHeight + 26
                            + DAT_UnitsState.units[target].buildingHeight);
                    if (flightTime > 0
                        && DAT_UnitsState.units[target].uid
                            == DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetUID
                        && DAT_UnitsState.units[target].logicalState == OpenSHC::Map::Units::ULS_NORMAL) {
                        MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::prepareProjectileTarget,
                            (&DAT_UnitsState))(DAT_CurrentUnitSlotID, target, flightTime);
                        MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::shootProjectile, (&DAT_UnitsState))(
                            DAT_CurrentUnitSlotID, OpenSHC::Map::Entities::ET_ARROW_AND_DEFAULT,
                            DAT_UnitsState.units[DAT_CurrentUnitSlotID].shootTargetMicroX,
                            DAT_UnitsState.units[DAT_CurrentUnitSlotID].shootTargetMicroY,
                            DAT_UnitsState.units[DAT_CurrentUnitSlotID].shootTargetZ + 30);
                        MACRO_CALL_MEMBER(OpenSHC::Audio::SFX::SFXState_Func::playSFXAtLocation, (&DAT_SFXState))(
                            DAT_UnitsState.units[DAT_CurrentUnitSlotID].x,
                            DAT_UnitsState.units[DAT_CurrentUnitSlotID].y,
                            OpenSHC::DE::SHCDE::FX_ARROW_FIRE);
                        arrowFired = TRUE;
                    }
                }
                if (!arrowFired) {
                    if (MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::findNearestShootableDeer,
                            (&DAT_UnitsState))(DAT_CurrentUnitSlotID)
                        != 0) {
                        DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                            = OpenSHC::Map::Units::States::USH_WAITING_0;
                        return;
                    }
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                        = OpenSHC::Map::Units::States::USH_GOING_TO_WORKPLACE;
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded
                        = OpenSHC::Map::Units::Pathfinding::DNE_DESTINATION_NEEDED;
                    return;
                }
            }
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame > 0) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber = 0;
            int const deer = DAT_UnitsState.units[DAT_CurrentUnitSlotID].shootTargetedUnit;
            if (DAT_UnitsState.units[deer].uid
                    == DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                        .targetedUnitUIDUnk_OR_someAppearTileUnk_OR_buildingUID_OR_pitchDitchUID_OR_entityUID
                && DAT_UnitsState.units[deer].dying != 0) {
                // the deer is shot: walk to the carcass
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                    = OpenSHC::Map::Units::States::USH_HUNTING_11;
                MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setDestinationForUnit, (&DAT_UnitsState))(
                    DAT_CurrentUnitSlotID, DAT_UnitsState.units[deer].x,
                    DAT_UnitsState.units[deer].y, 0);
                return;
            }
            if (MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::findNearestShootableDeer, (&DAT_UnitsState))(
                    DAT_CurrentUnitSlotID)
                != 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                    = OpenSHC::Map::Units::States::USH_WAITING_0;
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                = OpenSHC::Map::Units::States::USH_GOING_TO_WORKPLACE;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded
                = OpenSHC::Map::Units::Pathfinding::DNE_DESTINATION_NEEDED;
            // closing return: this arm falling out like the others loses the match
            return;
        } else if (state == OpenSHC::Map::Units::States::USH_HUNTING_11) {
            // walking to the carcass
            MACRO_CALL(OpenSHC::Map::Units_Func::IncrementAndOptionalUpdateAVValueRelated)(
                DAT_CurrentUnitSlotID, FALSE);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 513;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 16;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].movementSpeed = 1;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].stateBasedSpeed = 1;
            if (!MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::hasUnitReachedDestination,
                    (&DAT_UnitsState))(DAT_CurrentUnitSlotID)) {
                return;
            }
            MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setDestinationForUnit, (&DAT_UnitsState))(
                DAT_CurrentUnitSlotID,
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetX_2,
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetY_2, 0);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                = OpenSHC::Map::Units::States::USH_RETURNING_WITH_KILL;
            int const deer = DAT_UnitsState.units[DAT_CurrentUnitSlotID].shootTargetedUnit;
            if (DAT_UnitsState.units[deer].uid
                == DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                    .targetedUnitUIDUnk_OR_someAppearTileUnk_OR_buildingUID_OR_pitchDitchUID_OR_entityUID) {
                DAT_UnitsState.units[deer].updateTickTracker = 1000;
                return;
            }
            if (MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::findNearestShootableDeer, (&DAT_UnitsState))(
                    DAT_CurrentUnitSlotID)
                != 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                    = OpenSHC::Map::Units::States::USH_WAITING_0;
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                = OpenSHC::Map::Units::States::USH_GOING_TO_WORKPLACE;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded
                = OpenSHC::Map::Units::Pathfinding::DNE_DESTINATION_NEEDED;
        } else if (state == OpenSHC::Map::Units::States::USH_RETURNING_WITH_KILL) {
            // carrying the carcass to the hunter's post
            MACRO_CALL(OpenSHC::Map::Units_Func::IncrementAndOptionalUpdateAVValueRelated)(
                DAT_CurrentUnitSlotID, FALSE);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 257;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 16;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].movementSpeed = 2;
            if (!MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::hasUnitReachedDestination,
                    (&DAT_UnitsState))(DAT_CurrentUnitSlotID)) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.generic
                = OpenSHC::Map::Units::States::US_JESTER_ROAM_TO;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].disappearFadeAlphaCountdown = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].engineerManningSiegeStateRef_checkType = 2;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].cachedState
                = OpenSHC::Map::Units::States::USH_WORKING_3;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker = 0;
        } else if (state == OpenSHC::Map::Units::States::USH_WORKING_3) {
            // butchering
            MACRO_CALL(OpenSHC::Map::Units_Func::IncrementAndOptionalUpdateAVValueRelated)(
                DAT_CurrentUnitSlotID, FALSE);
            DAT_BuildingsState.buildings[huntersPost]
                .workers[DAT_UnitsState.units[DAT_CurrentUnitSlotID].workerIndex]
                = (short)DAT_CurrentUnitSlotID;
            if (MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::updateBuildingSignpostCounter,
                    (&DAT_BuildingsState))(
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].workplaceBuildingID_1, 1)
                == 0) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.generic
                = OpenSHC::Map::Units::States::US_JESTER_ROAM_TO;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].disappearFadeAlphaCountdown = 32;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].engineerManningSiegeStateRef_checkType = -2;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].cachedState
                = OpenSHC::Map::Units::States::USH_WAITING_0;
            MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::resetUnitMovementState, (&DAT_UnitsState))(
                DAT_CurrentUnitSlotID);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker = 0;
        } else if (state == OpenSHC::Map::Units::States::USH_AWAITING_STORE_SPACE) {
            // leaving the hunter's post with the meat
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 385;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 16;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].movementSpeed = 1;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x2ac = 1;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker++;
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker <= 20) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker = 0;
            int const granary
                = MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::getBuildingThatCanStoreThisResource,
                    (&DAT_BuildingsState))(OpenSHC::Game::Resources::RT_MEAT, 1,
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].owner);
            if (granary == 0
                && DAT_UnitsState.units[DAT_CurrentUnitSlotID].owner
                    == DAT_GameSynchronyState.currentPlayerSlotID) {
                MACRO_CALL(OpenSHC::Map::Units_Func::WarnIfPlayersGranaryIsFull)();
            }
            if (MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::buildingIsAccessible,
                    (&DAT_BuildingsState))(granary, 1)
                == 0) {
                return;
            }
            if (!MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setDestinationForUnit, (&DAT_UnitsState))(
                    DAT_CurrentUnitSlotID, DAT_BuildingsState.buildings[granary].buildingEntryX,
                    DAT_BuildingsState.buildings[granary].buildingEntryY, 0)) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetID_OR_targetBuildingID
                = (short)granary;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetUID
                = DAT_BuildingsState.buildings[granary].uid;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                = OpenSHC::Map::Units::States::USH_TAKING_GOODS_TO_STORE;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].resourceToDeposit = (short)MACRO_CALL(
                OpenSHC::Map::Units_Func::ComputeGoodsProduced)(DAT_CurrentUnitSlotID, 6, TRUE);
        } else if (state == OpenSHC::Map::Units::States::USH_TAKING_GOODS_TO_STORE) {
            // carrying the meat to the granary
            MACRO_CALL(OpenSHC::Map::Units_Func::IncrementAndOptionalUpdateAVValueRelated)(
                DAT_CurrentUnitSlotID, FALSE);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 385;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 16;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker++;
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker < 5) {
                return;
            }
            if (!MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::hasUnitReachedDestination,
                    (&DAT_UnitsState))(DAT_CurrentUnitSlotID)) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker = 0;
            if (MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::getResourceCountThatCanBeDeposited,
                    (&DAT_BuildingsState))(
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetID_OR_targetBuildingID,
                    OpenSHC::Game::Resources::RT_MEAT, 250)
                != 0) {
                MACRO_CALL_MEMBER(
                    OpenSHC::Map::Buildings::BuildingsState_Func::addResourceToStockpile, (&DAT_BuildingsState))(
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetID_OR_targetBuildingID,
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetUID,
                    OpenSHC::Game::Resources::RT_MEAT, 1, 250, 1);
                DAT_GameSynchronyState.finalResults
                    .finalFoodProduced[DAT_UnitsState.units[DAT_CurrentUnitSlotID].owner]++;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].resourceToDeposit--;
                MACRO_CALL_MEMBER(OpenSHC::Audio::SFX::SFXState_Func::playSFXAtLocation, (&DAT_SFXState))(
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].x,
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].y,
                    OpenSHC::DE::SHCDE::FX_STOCK_FOOD);
            } else {
                int const granary = MACRO_CALL_MEMBER(
                    OpenSHC::Map::Buildings::BuildingsState_Func::getBuildingThatCanStoreThisResource,
                    (&DAT_BuildingsState))(OpenSHC::Game::Resources::RT_MEAT, 1,
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].owner);
                if (MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::buildingIsAccessible,
                        (&DAT_BuildingsState))(granary, 1)
                    != 0) {
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetID_OR_targetBuildingID
                        = (short)granary;
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetUID
                        = DAT_BuildingsState.buildings[granary].uid;
                    MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setDestinationForUnit, (&DAT_UnitsState))(
                        DAT_CurrentUnitSlotID, DAT_BuildingsState.buildings[granary].buildingEntryX,
                        DAT_BuildingsState.buildings[granary].buildingEntryY, 0);
                } else {
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].resourceToDeposit = 0;
                }
            }
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].resourceToDeposit > 0) {
                return;
            }
            MACRO_CALL(OpenSHC::Map::Units_Func::IncrementAndOptionalUpdateAVValueRelated)(
                DAT_CurrentUnitSlotID, TRUE);
            if (MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setWorkplaceBuildingEntryAsTarget,
                    (&DAT_UnitsState))(DAT_CurrentUnitSlotID, 1)) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                    = OpenSHC::Map::Units::States::USH_GOING_TO_WORKPLACE;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 1;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded
                    = OpenSHC::Map::Units::Pathfinding::DNE_DESTINATION_NEEDED;
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].logicalState
                = OpenSHC::Map::Units::ULS_REMOVE;
        } else if (state == OpenSHC::Map::Units::States::USH_GOING_TO_WORKPLACE) {
            // walking to the hunter's post
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].movementSpeed = 1;
            MACRO_CALL(OpenSHC::Map::Units_Func::IncrementAndOptionalUpdateAVValueRelated)(
                DAT_CurrentUnitSlotID, FALSE);
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded
                != OpenSHC::Map::Units::Pathfinding::DNE_DESTINATION_HAS_BEEN_SET) {
                if (MACRO_CALL(OpenSHC::Map::Units_Func::UpdateWorker_ConsiderTakingABreakUnk)(
                        DAT_CurrentUnitSlotID)) {
                    return;
                }
                if (MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setDestinationForUnit, (&DAT_UnitsState))(
                        DAT_CurrentUnitSlotID,
                        DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetX_2,
                        DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetY_2, 0)) {
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded
                        = OpenSHC::Map::Units::Pathfinding::DNE_DESTINATION_HAS_BEEN_SET;
                } else {
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.generic
                        = OpenSHC::Map::Units::States::US_DISAPPEAR;
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker = 0;
                    return;
                }
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 1;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 16;
            if (!MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::hasUnitReachedDestination,
                    (&DAT_UnitsState))(DAT_CurrentUnitSlotID)) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].substate
                = (DAT_GameCore.mapTimeInTicks & 1) + 2;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                = OpenSHC::Map::Units::States::USH_WAITING_0;
        } else if (state == OpenSHC::Map::Units::States::USH_RESTING_7) {
            // idling at the hunter's post
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSpeed = 2;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x58 = 1;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x2ac = 1;
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].substate == 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                    = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.field_0x3984
                          [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
            } else if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].substate == 1) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                    = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.field_0x3a1c
                          [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
            } else if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].substate == 2) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                    = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.field_0x3a9c
                          [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
            } else {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                    = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.field_0x3b5c
                          [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
            }
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame <= 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber = 657;
                DAT_UnitHasBecomeIdle = 1;
            } else {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber
                    = DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame + 656;
            }
            int const idle = DAT_UnitHasBecomeIdle;
            if (MACRO_CALL(OpenSHC::Map::Units_Func::SetStateToFreetimeWalking)(
                    DAT_CurrentUnitSlotID, idle, 2)) {
                return;
            }
            if (idle == 0) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].substate++;
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].substate > 1) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].substate = 0;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                = OpenSHC::Map::Units::States::USH_WAITING_0;
        } else if (state == OpenSHC::Map::Units::States::USH_WAITING_8) {
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSpeed = 2;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x58 = 1;
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].substate > 1) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].substate = 0;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber = 0;
            }
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].substate == 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                    = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.field_0x3c6c
                          [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
                if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame <= 0) {
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber = 656;
                    DAT_UnitHasBecomeIdle = 1;
                } else {
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber
                        = DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame + 640;
                }
            } else {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                    = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.field_0x3c94
                          [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
                if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame <= 0) {
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber = 704;
                    DAT_UnitHasBecomeIdle = 1;
                } else {
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber
                        = DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame + 689;
                }
            }
            if (DAT_UnitHasBecomeIdle == 0) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].substate++;
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].substate >= 2) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].substate = 0;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                = OpenSHC::Map::Units::States::USH_WAITING_0;
        } else if (state == OpenSHC::Map::Units::States::US_UNKNOWN_121) {
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 1;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 16;
            MACRO_CALL(OpenSHC::Map::Units_Func::SetRestingForUnit)(DAT_CurrentUnitSlotID);
        } else if (state == OpenSHC::Map::Units::States::US_UNKNOWN_108) {
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].stateBasedSpeed = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 1;
        } else if (state == OpenSHC::Map::Units::States::USH_ATTACKING) {
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSpeed = 2;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.field_0x3d08
                      [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame <= 0) {
                DAT_UnitHasBecomeIdle = 1;
            } else {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber
                    = DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                          .facingDirectionMapOrientationCorrected
                    + 961 + DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame * 8;
            }
            if (DAT_UnitHasBecomeIdle == 0) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber = 0;
            MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::resumeMovementIfNoAttackTarget,
                (&DAT_UnitsState))(DAT_CurrentUnitSlotID);
        } else if (state == OpenSHC::Map::Units::States::US_DEATH_01) {
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].facingDirection = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSpeed = 3;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.ANIM_Worker_Shared1
                      [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame <= 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber = 728;
                DAT_UnitHasBecomeIdle = 1;
            } else {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber
                    = DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame + 704;
            }
            if (DAT_UnitHasBecomeIdle != 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.generic
                    = OpenSHC::Map::Units::States::US_DISAPPEAR;
            }
        } else if (state == OpenSHC::Map::Units::States::US_DEATH_03) {
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].facingDirection = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSpeed = 3;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.ANIM_Worker_Shared1
                      [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame <= 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber = 752;
                DAT_UnitHasBecomeIdle = 1;
            } else {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber
                    = DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame + 728;
            }
            if (DAT_UnitHasBecomeIdle != 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.generic
                    = OpenSHC::Map::Units::States::US_DISAPPEAR;
            }
        } else if (MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::checkIfCitizenUnitIsAliveBasedOnState,
                       (&DAT_UnitsState))(DAT_CurrentUnitSlotID)) {
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].facingDirection = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSpeed = 3;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.ANIM_Worker_Shared1
                      [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame <= 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber = 776;
                DAT_UnitHasBecomeIdle = 1;
            } else {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber
                    = DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame + 752;
            }
            if (DAT_UnitHasBecomeIdle != 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.generic
                    = OpenSHC::Map::Units::States::US_DISAPPEAR;
            }
        } else if (state == OpenSHC::Map::Units::States::US_JESTER_ROAM_TO) {
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].disappearFadeAlphaCountdown
                += DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                       .engineerManningSiegeStateRef_checkType;
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].disappearFadeAlphaCountdown < 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].disappearFadeAlphaCountdown = 0;
            } else if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].disappearFadeAlphaCountdown
                >= 32) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].disappearFadeAlphaCountdown = 31;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker++;
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker <= 16) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].disappearFadeAlphaCountdown = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.generic
                = DAT_UnitsState.units[DAT_CurrentUnitSlotID].cachedState;
            if ((char)DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                    .engineerManningSiegeStateRef_checkType
                > 0) {
                MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::commitUnitLocation, (&DAT_UnitsState))(
                    DAT_CurrentUnitSlotID);
                MACRO_CALL_MEMBER(
                    OpenSHC::Map::Buildings::BuildingsState_Func::setBuildingToAppleFarm, (&DAT_BuildingsState))(
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].workplaceBuildingID_1);
            }
            MACRO_CALL_MEMBER(
                OpenSHC::Map::Buildings::BuildingsState_Func::updateBuildingSignpostCounter, (&DAT_BuildingsState))(
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].workplaceBuildingID_1, 2);
        } else if (state == OpenSHC::Map::Units::States::US_DISAPPEAR) {
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].disappearFadeAlphaCountdown++;
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].disappearFadeAlphaCountdown > 32) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].disappearFadeAlphaCountdown = 32;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker++;
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker <= 32) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].logicalState
                = OpenSHC::Map::Units::ULS_REMOVE;
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].killedFlagUnk != 0) {
                return;
            }
            MACRO_CALL_MEMBER(OpenSHC::Game::GameStateStructures_Func::setLastEncounteredTroopUnit, (&DAT_GameState))(
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].owner, DAT_CurrentUnitSlotID);
        } else {
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.hunter
                = OpenSHC::Map::Units::States::USH_WAITING_0;
            MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::makeUnitStopWalkingByClearingPathProgressState,
                (&DAT_UnitsState))(DAT_CurrentUnitSlotID);
        }
    }

}
}
