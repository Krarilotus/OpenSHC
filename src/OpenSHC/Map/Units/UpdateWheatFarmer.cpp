#include "../Units.func.hpp"

#include "OpenSHC/Audio/SFX/SFXState.func.hpp"
#include "OpenSHC/Game/GameStateStructures.func.hpp"
#include "OpenSHC/Map/Buildings/BuildingsState.func.hpp"
#include "OpenSHC/Map/Navigation/DirectionAlgorithmState.func.hpp"
#include "OpenSHC/Map/Units/UnitsState.func.hpp"
#include "OpenSHC/DE/SHCDE/eSFX.hpp"
#include "OpenSHC/Game/Resources/ResourceType.hpp"
#include "OpenSHC/Map/Units/Pathfinding/DestinationNeededEnum.hpp"
#include "OpenSHC/Map/Units/States/UnitState.hpp"
#include "OpenSHC/Map/Units/States/UnitState_WheatFarmer.hpp"
#include "OpenSHC/Map/Units/UnitLogicState.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_CurrentUnitSlotID.hpp"
#include "OpenSHC/Globals/DAT_DirectionAlgorithmState.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_SFXState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_UnitHasBecomeIdle.hpp"
#include "OpenSHC/Globals/DAT_UnitPropertiesDefinedData.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

namespace OpenSHC {
namespace Map {

    // FUNCTION: STRONGHOLDCRUSADER 0x005521D0
    void Units::UpdateWheatFarmer()
    {
        int const farm = DAT_UnitsState.units[DAT_CurrentUnitSlotID].workplaceBuildingID_1;
        DAT_UnitsState.units[DAT_CurrentUnitSlotID].unitTypeSpecificRestingState = 1;
        OpenSHC::Map::Units::States::UnitState_WheatFarmerShort const state
            = DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.wheatFarmer;
        if (state == OpenSHC::Map::Units::States::USWF_WAITING_0) {
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].isDisappearingUnk != 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].disappearFadeAlphaCountdown--;
                if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].disappearFadeAlphaCountdown >= 0) {
                    return;
                }
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].disappearFadeAlphaCountdown = 0;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].isDisappearingUnk = 0;
                return;
            }
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].goToRallyPoint == 0) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].goToRallyPoint = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.wheatFarmer
                = OpenSHC::Map::Units::States::USWF_GOING_TO_WORKPLACE;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded
                = OpenSHC::Map::Units::Pathfinding::DNE_UNKNOWN_2;
            return;
        }
        if (state == OpenSHC::Map::Units::States::USWF_WAITING_1) {
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSpeed = 2;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x58 = 1;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x2ac = 1;
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].substate == 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                    = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.field_0x4bf4
                          [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
            } else {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                    = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.field_0x4c9c
                          [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
            }
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame <= 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber = 768;
                DAT_UnitHasBecomeIdle = 1;
            } else {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber
                    = DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame + 768;
            }
            // read once: the original keeps the flag in a register across the call
            int const idle = DAT_UnitHasBecomeIdle;
            if (MACRO_CALL(OpenSHC::Map::Units_Func::SetStateToFreetimeWalking)(
                    DAT_CurrentUnitSlotID, idle, 0)) {
                return;
            }
            if (idle == 0) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber = 0;
            if (!MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::isFarmTileReadyForWheatStageChange,
                    (&DAT_BuildingsState))(farm)) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.generic
                = DAT_BuildingsState.buildings[farm].farmGrowState;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationYPosition
                = DAT_ViewportRenderState
                      .tileTranslationMatrix_YComponent[DAT_BuildingsState.farmerDestinationTile];
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationXPosition
                = DAT_BuildingsState.farmerDestinationTile
                - DAT_ViewportRenderState
                      .translationMatrix[DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                              .destinationYPosition]
                      .addXgetTile;
            if (!MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setDestinationForUnit, (&DAT_UnitsState))(
                    DAT_CurrentUnitSlotID,
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationXPosition,
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationYPosition, 0)) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.wheatFarmer
                    = OpenSHC::Map::Units::States::USWF_WAITING_1;
                return;
            }
            MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::changeDestinationByAmount, (&DAT_UnitsState))(
                DAT_CurrentUnitSlotID, 1);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationTilePosition
                = DAT_BuildingsState.farmerDestinationTile;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetedBuildingTile
                = DAT_BuildingsState.farmerDestinationTile;
            return;
        } else if (state == OpenSHC::Map::Units::States::USWF_GOING_TO_WORKPLACE) {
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
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber = 0;
            if (!MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::hasUnitReachedDestination,
                    (&DAT_UnitsState))(DAT_CurrentUnitSlotID)) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.wheatFarmer
                = OpenSHC::Map::Units::States::USWF_WAITING_1;
            return;
        } else if (state == OpenSHC::Map::Units::States::USWF_WORKING_3) {
            // walking to the field to plough
            MACRO_CALL(OpenSHC::Map::Units_Func::IncrementAndOptionalUpdateAVValueRelated)(
                DAT_CurrentUnitSlotID, FALSE);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 16;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset
                = DAT_UnitsState.units[DAT_CurrentUnitSlotID].currentIndexInPathPlan
                    < DAT_UnitsState.units[DAT_CurrentUnitSlotID].totalSizeOfPathPlan
                // a ternary: the original picks the frame offset without a branch
                ? 1
                : 129;
            if (!MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::hasUnitReachedDestination,
                    (&DAT_UnitsState))(DAT_CurrentUnitSlotID)) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.wheatFarmer
                = OpenSHC::Map::Units::States::USWF_WORKING_4;
            int const tile = DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationTilePosition;
            DAT_UnitHasBecomeIdle = 0;
            MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::DirectionAlgorithmState_Func::calculateOrientation,
                (&DAT_DirectionAlgorithmState))(DAT_UnitsState.units[DAT_CurrentUnitSlotID].x,
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].y,
                tile
                    - DAT_ViewportRenderState
                        .translationMatrix[DAT_ViewportRenderState.tileTranslationMatrix_YComponent[tile]]
                        .addXgetTile,
                DAT_ViewportRenderState.tileTranslationMatrix_YComponent[tile]);
            if (DAT_DirectionAlgorithmState.orientation == 15) {
                DAT_DirectionAlgorithmState.orientation = 4;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].facingDirection
                = DAT_DirectionAlgorithmState.orientation;
            return;
        } else if (state == OpenSHC::Map::Units::States::USWF_WORKING_4) {
            // ploughing
            MACRO_CALL(OpenSHC::Map::Units_Func::IncrementAndOptionalUpdateAVValueRelated)(
                DAT_CurrentUnitSlotID, FALSE);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x58 = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x37e = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].substate = 1;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.field_0x4ce8
                      [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame <= 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber
                    = DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                          .facingDirectionMapOrientationCorrected
                    + 129;
                DAT_UnitHasBecomeIdle = 1;
            } else {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber
                    = DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                          .facingDirectionMapOrientationCorrected
                    + 129 + DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame * 8;
            }
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber == 8) {
                DAT_TileMapState.DamageLayer[DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                        .destinationTilePosition] = 1;
            }
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber == 4
                && DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                    .animationCycleNumberHasJustIncremented) {
                MACRO_CALL_MEMBER(OpenSHC::Audio::SFX::SFXState_Func::playSFXAtLocation, (&DAT_SFXState))(
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].x,
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].y, OpenSHC::DE::SHCDE::FX_HOE);
            }
            if (DAT_UnitHasBecomeIdle == 0) {
                return;
            }
            if (!MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::isFarmTileReadyForWheatStageChange,
                    (&DAT_BuildingsState))(farm)
                || DAT_BuildingsState.buildings[farm].farmGrowState != 3) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.wheatFarmer
                    = OpenSHC::Map::Units::States::USWF_GOING_TO_WORKPLACE;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded
                    = OpenSHC::Map::Units::Pathfinding::DNE_UNKNOWN_2;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber = 0;
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.wheatFarmer
                = OpenSHC::Map::Units::States::USWF_WORKING_3;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationYPosition
                = DAT_ViewportRenderState
                      .tileTranslationMatrix_YComponent[DAT_BuildingsState.farmerDestinationTile];
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationXPosition
                = DAT_BuildingsState.farmerDestinationTile
                - DAT_ViewportRenderState
                      .translationMatrix[DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                              .destinationYPosition]
                      .addXgetTile;
            MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setDestinationForUnit, (&DAT_UnitsState))(
                DAT_CurrentUnitSlotID,
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationXPosition,
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationYPosition, 0);
            MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::changeDestinationByAmount, (&DAT_UnitsState))(
                DAT_CurrentUnitSlotID, 1);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationTilePosition
                = DAT_BuildingsState.farmerDestinationTile;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetedBuildingTile
                = DAT_BuildingsState.farmerDestinationTile;
            return;
        } else if (state == OpenSHC::Map::Units::States::USWF_WORKING_5) {
            // walking to the next tile to sow
            MACRO_CALL(OpenSHC::Map::Units_Func::IncrementAndOptionalUpdateAVValueRelated)(
                DAT_CurrentUnitSlotID, FALSE);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 257;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 16;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x58 = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].substate = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber = 0;
            if (!MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::hasUnitReachedDestination,
                    (&DAT_UnitsState))(DAT_CurrentUnitSlotID)) {
                return;
            }
            DAT_TileMapState
                .DamageLayer[DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationTilePosition]
                = 2;
            if (!MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::isFarmTileReadyForWheatStageChange,
                    (&DAT_BuildingsState))(farm)
                || DAT_BuildingsState.buildings[farm].farmGrowState != 5) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.wheatFarmer
                    = OpenSHC::Map::Units::States::USWF_GOING_TO_WORKPLACE;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded
                    = OpenSHC::Map::Units::Pathfinding::DNE_UNKNOWN_2;
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationYPosition
                = DAT_ViewportRenderState
                      .tileTranslationMatrix_YComponent[DAT_BuildingsState.farmerDestinationTile];
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationXPosition
                = DAT_BuildingsState.farmerDestinationTile
                - DAT_ViewportRenderState
                      .translationMatrix[DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                              .destinationYPosition]
                      .addXgetTile;
            MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setDestinationForUnit, (&DAT_UnitsState))(
                DAT_CurrentUnitSlotID,
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationXPosition,
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationYPosition, 0);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationTilePosition
                = DAT_BuildingsState.farmerDestinationTile;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetedBuildingTile
                = DAT_BuildingsState.farmerDestinationTile;
            return;
        } else if (state == OpenSHC::Map::Units::States::USWF_WORKING_6) {
            // walking to the wheat to harvest
            MACRO_CALL(OpenSHC::Map::Units_Func::IncrementAndOptionalUpdateAVValueRelated)(
                DAT_CurrentUnitSlotID, FALSE);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 16;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x58 = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset
                = DAT_UnitsState.units[DAT_CurrentUnitSlotID].currentIndexInPathPlan
                    < DAT_UnitsState.units[DAT_CurrentUnitSlotID].totalSizeOfPathPlan
                // a ternary: the original picks the frame offset without a branch
                ? 385
                : 513;
            if (!MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::hasUnitReachedDestination,
                    (&DAT_UnitsState))(DAT_CurrentUnitSlotID)) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.wheatFarmer
                = OpenSHC::Map::Units::States::USWF_WORKING_7;
            int const tile = DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationTilePosition;
            DAT_UnitHasBecomeIdle = 0;
            MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::DirectionAlgorithmState_Func::calculateOrientation,
                (&DAT_DirectionAlgorithmState))(DAT_UnitsState.units[DAT_CurrentUnitSlotID].x,
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].y,
                tile
                    - DAT_ViewportRenderState
                        .translationMatrix[DAT_ViewportRenderState.tileTranslationMatrix_YComponent[tile]]
                        .addXgetTile,
                DAT_ViewportRenderState.tileTranslationMatrix_YComponent[tile]);
            if (DAT_DirectionAlgorithmState.orientation == 15) {
                DAT_DirectionAlgorithmState.orientation = 4;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].facingDirection
                = DAT_DirectionAlgorithmState.orientation;
            MACRO_CALL_MEMBER(OpenSHC::Audio::SFX::SFXState_Func::playSFXAtLocation, (&DAT_SFXState))(
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].x,
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].y, OpenSHC::DE::SHCDE::FX_HARVEST);
            return;
        } else if (state == OpenSHC::Map::Units::States::USWF_WORKING_7) {
            // harvesting
            MACRO_CALL(OpenSHC::Map::Units_Func::IncrementAndOptionalUpdateAVValueRelated)(
                DAT_CurrentUnitSlotID, FALSE);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x58 = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x37e = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.field_0x4d10
                      [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame <= 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber
                    = DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                          .facingDirectionMapOrientationCorrected
                    + 513;
                DAT_UnitHasBecomeIdle = 1;
            } else {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber
                    = DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                          .facingDirectionMapOrientationCorrected
                    + 513 + DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame * 8;
            }
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber == 1
                && DAT_TileMapState.DamageLayer
                        [DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationTilePosition]
                    < 120) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].resourcesGatheredCount++;
                if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].resourcesGatheredCount >= 3) {
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].resourcesGatheredCount = 0;
                    DAT_TileMapState.DamageLayer
                        [DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationTilePosition] = 121;
                } else {
                    DAT_TileMapState.DamageLayer
                        [DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationTilePosition] = 120;
                }
            }
            if (DAT_UnitHasBecomeIdle == 0) {
                return;
            }
            if (!MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::isFarmTileReadyForWheatStageChange,
                    (&DAT_BuildingsState))(farm)
                || (DAT_BuildingsState.buildings[farm].farmGrowState != 6
                    && DAT_BuildingsState.buildings[farm].farmGrowState != 8)) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.wheatFarmer
                    = OpenSHC::Map::Units::States::USWF_GOING_TO_WORKPLACE;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded
                    = OpenSHC::Map::Units::Pathfinding::DNE_DESTINATION_NEEDED;
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.generic
                = DAT_BuildingsState.buildings[farm].farmGrowState;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationYPosition
                = DAT_ViewportRenderState
                      .tileTranslationMatrix_YComponent[DAT_BuildingsState.farmerDestinationTile];
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationXPosition
                = DAT_BuildingsState.farmerDestinationTile
                - DAT_ViewportRenderState
                      .translationMatrix[DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                              .destinationYPosition]
                      .addXgetTile;
            MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setDestinationForUnit, (&DAT_UnitsState))(
                DAT_CurrentUnitSlotID,
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationXPosition,
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationYPosition, 0);
            MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::changeDestinationByAmount, (&DAT_UnitsState))(
                DAT_CurrentUnitSlotID, 1);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationTilePosition
                = DAT_BuildingsState.farmerDestinationTile;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetedBuildingTile
                = DAT_BuildingsState.farmerDestinationTile;
            return;
        } else if (state == OpenSHC::Map::Units::States::USWF_WORKING_8) {
            // walking to the next tile to harvest
            MACRO_CALL(OpenSHC::Map::Units_Func::IncrementAndOptionalUpdateAVValueRelated)(
                DAT_CurrentUnitSlotID, FALSE);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 1;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 16;
            if (!MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::hasUnitReachedDestination,
                    (&DAT_UnitsState))(DAT_CurrentUnitSlotID)) {
                return;
            }
            DAT_TileMapState
                .DamageLayer[DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationTilePosition]
                = 120;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.wheatFarmer
                = OpenSHC::Map::Units::States::USWF_AWAITING_STORE_SPACE;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber = 0;
            return;
        } else if (state == OpenSHC::Map::Units::States::USWF_AWAITING_STORE_SPACE) {
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 641;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 16;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x2ac = 1;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker++;
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker <= 10) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker = 0;
            int const storage
                = MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::getBuildingThatCanStoreThisResource,
                    (&DAT_BuildingsState))(OpenSHC::Game::Resources::RT_WHEAT, 1,
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].owner);
            if (storage == 0
                && DAT_UnitsState.units[DAT_CurrentUnitSlotID].owner
                    == DAT_GameSynchronyState.currentPlayerSlotID) {
                MACRO_CALL(OpenSHC::Map::Units_Func::PlayStockpileIsFullWarning)();
            }
            if (MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::buildingIsAccessible,
                    (&DAT_BuildingsState))(storage, 1)
                == 0) {
                return;
            }
            if (!MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setDestinationForUnit, (&DAT_UnitsState))(
                    DAT_CurrentUnitSlotID, DAT_BuildingsState.buildings[storage].buildingEntryX,
                    DAT_BuildingsState.buildings[storage].buildingEntryY, 0)) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetID_OR_targetBuildingID
                = (short)storage;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetUID
                = DAT_BuildingsState.buildings[storage].uid;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.wheatFarmer
                = OpenSHC::Map::Units::States::USWF_TAKING_GOODS_TO_STORE;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].resourceToDeposit = (short)MACRO_CALL(
                OpenSHC::Map::Units_Func::ComputeGoodsProduced)(DAT_CurrentUnitSlotID, 2, FALSE);
            return;
        } else if (state == OpenSHC::Map::Units::States::USWF_TAKING_GOODS_TO_STORE) {
            MACRO_CALL(OpenSHC::Map::Units_Func::IncrementAndOptionalUpdateAVValueRelated)(
                DAT_CurrentUnitSlotID, FALSE);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 641;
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
            if (MACRO_CALL_MEMBER(
                    OpenSHC::Map::Buildings::BuildingsState_Func::canBuildingStoreTheAmount, (&DAT_BuildingsState))(
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetID_OR_targetBuildingID,
                    OpenSHC::Game::Resources::RT_WHEAT, 32)
                != 0) {
                MACRO_CALL_MEMBER(
                    OpenSHC::Map::Buildings::BuildingsState_Func::addResourceToStockpile, (&DAT_BuildingsState))(
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetID_OR_targetBuildingID,
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetUID,
                    OpenSHC::Game::Resources::RT_WHEAT, 1, 32, 1);
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].resourceToDeposit--;
                MACRO_CALL_MEMBER(OpenSHC::Audio::SFX::SFXState_Func::playSFXAtLocation, (&DAT_SFXState))(
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].x,
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].y,
                    OpenSHC::DE::SHCDE::FX_STOCK_WHEAT);
            } else {
                // the stockpile is full: look for another one
                int const storage = MACRO_CALL_MEMBER(
                    OpenSHC::Map::Buildings::BuildingsState_Func::getBuildingThatCanStoreThisResource,
                    (&DAT_BuildingsState))(OpenSHC::Game::Resources::RT_WHEAT, 1,
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].owner);
                if (MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::buildingIsAccessible,
                        (&DAT_BuildingsState))(storage, 1)
                    != 0) {
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetID_OR_targetBuildingID
                        = (short)storage;
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetUID
                        = DAT_BuildingsState.buildings[storage].uid;
                    if (!MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setDestinationForUnit,
                            (&DAT_UnitsState))(DAT_CurrentUnitSlotID,
                            DAT_BuildingsState.buildings[storage].buildingEntryX,
                            DAT_BuildingsState.buildings[storage].buildingEntryY, 0)) {
                        DAT_UnitsState.units[DAT_CurrentUnitSlotID].resourceToDeposit = 0;
                    }
                } else {
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].resourceToDeposit = 0;
                }
            }
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].resourceToDeposit > 0) {
                return;
            }
            // read again, not `farm`: the original reloads the workplace after the calls
            int const workplace = DAT_UnitsState.units[DAT_CurrentUnitSlotID].workplaceBuildingID_1;
            if (!MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::isFarmTileReadyForWheatStageChange,
                    (&DAT_BuildingsState))(workplace)
                || (DAT_BuildingsState.buildings[workplace].farmGrowState != 6
                    && DAT_BuildingsState.buildings[workplace].farmGrowState != 8)) {
                MACRO_CALL(OpenSHC::Map::Units_Func::IncrementAndOptionalUpdateAVValueRelated)(
                    DAT_CurrentUnitSlotID, TRUE);
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.wheatFarmer
                    = OpenSHC::Map::Units::States::USWF_GOING_TO_WORKPLACE;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded
                    = OpenSHC::Map::Units::Pathfinding::DNE_DESTINATION_NEEDED;
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.generic
                = DAT_BuildingsState.buildings[workplace].farmGrowState;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationYPosition
                = DAT_ViewportRenderState
                      .tileTranslationMatrix_YComponent[DAT_BuildingsState.farmerDestinationTile];
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationXPosition
                = DAT_BuildingsState.farmerDestinationTile
                - DAT_ViewportRenderState
                      .translationMatrix[DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                              .destinationYPosition]
                      .addXgetTile;
            if (MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setDestinationForUnit, (&DAT_UnitsState))(
                    DAT_CurrentUnitSlotID,
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationXPosition,
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationYPosition, 0)) {
                MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::changeDestinationByAmount, (&DAT_UnitsState))(
                    DAT_CurrentUnitSlotID, 1);
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationTilePosition
                    = DAT_BuildingsState.farmerDestinationTile;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetedBuildingTile
                    = DAT_BuildingsState.farmerDestinationTile;
                return;
            }
            MACRO_CALL(OpenSHC::Map::Units_Func::IncrementAndOptionalUpdateAVValueRelated)(
                DAT_CurrentUnitSlotID, TRUE);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.wheatFarmer
                = OpenSHC::Map::Units::States::USWF_GOING_TO_WORKPLACE;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded
                = OpenSHC::Map::Units::Pathfinding::DNE_DESTINATION_NEEDED;
            return;
        } else if (state == OpenSHC::Map::Units::States::US_UNKNOWN_121) {
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 1;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 16;
            MACRO_CALL(OpenSHC::Map::Units_Func::SetRestingForUnit)(DAT_CurrentUnitSlotID);
            return;
        } else if (state == OpenSHC::Map::Units::States::US_UNKNOWN_108) {
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].stateBasedSpeed = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 1;
            return;
        } else if (state == OpenSHC::Map::Units::States::US_DEATH_01) {
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].facingDirection = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSpeed = 2;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.ANIM_Worker_Shared1
                      [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame <= 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber = 1440;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.generic
                    = OpenSHC::Map::Units::States::US_DISAPPEAR;
                DAT_UnitHasBecomeIdle = 1;
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber
                = DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame + 1416;
        } else {
            if (MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::checkIfCitizenUnitIsAliveBasedOnState,
                    (&DAT_UnitsState))(DAT_CurrentUnitSlotID)) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].facingDirection = 0;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSpeed = 2;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 0;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                    = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.ANIM_Worker_Shared1
                          [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
                if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame <= 0) {
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber = 1416;
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.generic
                        = OpenSHC::Map::Units::States::US_DISAPPEAR;
                    DAT_UnitHasBecomeIdle = 1;
                    return;
                }
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber
                    = DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame + 1392;
            } else {
                if (state == OpenSHC::Map::Units::States::US_DISAPPEAR) {
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].disappearFadeAlphaCountdown++;
                    if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].disappearFadeAlphaCountdown
                        > 32) {
                        DAT_UnitsState.units[DAT_CurrentUnitSlotID].disappearFadeAlphaCountdown
                            = 32;
                    }
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker++;
                    if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker > 32) {
                        DAT_UnitsState.units[DAT_CurrentUnitSlotID].logicalState
                            = OpenSHC::Map::Units::ULS_REMOVE;
                        if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].killedFlagUnk == 0) {
                            MACRO_CALL_MEMBER(OpenSHC::Game::GameStateStructures_Func::setLastEncounteredTroopUnit,
                                (&DAT_GameState))(
                                DAT_UnitsState.units[DAT_CurrentUnitSlotID].owner,
                                DAT_CurrentUnitSlotID);
                        }
                    }
                    DAT_BuildingsState
                        .buildings[DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                                .workplaceBuildingID_1]
                        .idleTimerUnk = 4000;
                    return;
                }
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.generic
                    = OpenSHC::Map::Units::States::US_IDLEUnk;
                MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::makeUnitStopWalkingByClearingPathProgressState,
                    (&DAT_UnitsState))(DAT_CurrentUnitSlotID);
                return;
            }
        }
        if (DAT_UnitHasBecomeIdle != 0) {
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.generic
                = OpenSHC::Map::Units::States::US_DISAPPEAR;
        }
    }

}
}
