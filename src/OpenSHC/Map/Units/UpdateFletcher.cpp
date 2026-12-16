#include "../Units.func.hpp"

#include "OpenSHC/Audio/SFX/SFXState.func.hpp"
#include "OpenSHC/Game/GameStateStructures.func.hpp"
#include "OpenSHC/Map/Buildings/BuildingsState.func.hpp"
#include "OpenSHC/Map/Units/UnitsState.func.hpp"
#include "OpenSHC/DE/SHCDE/eSFX.hpp"
#include "OpenSHC/Game/GameMode.hpp"
#include "OpenSHC/Game/Resources/ResourceType.hpp"
#include "OpenSHC/Map/Units/Pathfinding/DestinationNeededEnum.hpp"
#include "OpenSHC/Map/Units/States/UnitState.hpp"
#include "OpenSHC/Map/Units/States/UnitState_Fletcher.hpp"
#include "OpenSHC/Map/Units/UnitLogicState.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_CurrentUnitSlotID.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_SFXState.hpp"
#include "OpenSHC/Globals/DAT_UnitHasBecomeIdle.hpp"
#include "OpenSHC/Globals/DAT_UnitPropertiesDefinedData.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/SEC_RNG.hpp"

namespace OpenSHC {
namespace Map {

    // FUNCTION: STRONGHOLDCRUSADER 0x0054D8F0
    void Units::UpdateFletcher()
    {
        if (DAT_GameSynchronyState.currentGameMode != OpenSHC::Game::GM_SOLITARY) {
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].movementSpeed = 2;
        }
        DAT_UnitsState.units[DAT_CurrentUnitSlotID].unitTypeSpecificRestingState
            = OpenSHC::Map::Units::States::USF_WAITING_OR_RESTING;
        OpenSHC::Map::Units::States::UnitState_FletcherShort const state
            = DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.fletcher;
        if (state == OpenSHC::Map::Units::States::USF_WAITING) {
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].resourceToDeposit = 0;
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
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.fletcher
                    = OpenSHC::Map::Units::States::USF_GOING_TO_WORKPLACE;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded
                    = OpenSHC::Map::Units::Pathfinding::DNE_UNKNOWN_2;
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber = 0;
            // a crossbow needs three pieces of wood, a bow two
            // a ternary: the original picks the amount without a branch
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].poleturner_spearOrPike
                = DAT_BuildingsState
                        .buildings[DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                                .workplaceBuildingID_1]
                        .producedItemType
                    != OpenSHC::Game::Resources::RT_BOW
                ? 3
                : 2;
            int const stockpile = MACRO_CALL_MEMBER(
                OpenSHC::Map::Buildings::BuildingsState_Func::getStorageBuildingForResourceTypeAndAmount,
                (&DAT_BuildingsState))(OpenSHC::Game::Resources::RT_WOOD, 1,
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].owner);
            DAT_BuildingsState
                .buildings[DAT_UnitsState.units[DAT_CurrentUnitSlotID].workplaceBuildingID_1]
                .producedItemTypeNext
                = DAT_BuildingsState
                      .buildings[DAT_UnitsState.units[DAT_CurrentUnitSlotID].workplaceBuildingID_1]
                      .producedItemType;
            if (MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::buildingIsAccessible,
                    (&DAT_BuildingsState))(stockpile, 1)
                != 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker = 0;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetID_OR_targetBuildingID
                    = (short)stockpile;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetUID
                    = DAT_BuildingsState.buildings[stockpile].uid;
                if (MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setDestinationForUnit, (&DAT_UnitsState))(
                        DAT_CurrentUnitSlotID,
                        DAT_BuildingsState.buildings[stockpile].buildingEntryX,
                        DAT_BuildingsState.buildings[stockpile].buildingEntryY, 0)) {
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.fletcher
                        = OpenSHC::Map::Units::States::USF_GOING_TO_GET_SUPPLIES;
                    return;
                }
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.fletcher
                    = OpenSHC::Map::Units::States::USF_WAITING_OR_RESTING;
                return;
            } else {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.fletcher
                    = OpenSHC::Map::Units::States::USF_WAITING_OR_RESTING;
            }
        } else if (state == OpenSHC::Map::Units::States::USF_GOING_TO_GET_SUPPLIES) {
            // taking wood from the stockpile
            MACRO_CALL(OpenSHC::Map::Units_Func::IncrementAndOptionalUpdateAVValueRelated)(
                DAT_CurrentUnitSlotID, FALSE);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 1;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 16;
            if (!MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::hasUnitReachedDestination,
                    (&DAT_UnitsState))(DAT_CurrentUnitSlotID)) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber = 0;
            // getBuildingResourceAmountByUid's test written out: the original has it in place here, with no call
            int wood = 0;
            if (DAT_BuildingsState
                    .buildings[DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                            .targetID_OR_targetBuildingID]
                    .uid
                == DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetUID) {
                wood = DAT_BuildingsState
                           .buildings[DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                                   .targetID_OR_targetBuildingID]
                           .resources[OpenSHC::Game::Resources::RT_WOOD];
            }
            if (wood <= 0) {
                int const stockpile = MACRO_CALL_MEMBER(
                    OpenSHC::Map::Buildings::BuildingsState_Func::getStorageBuildingForResourceTypeAndAmount,
                    (&DAT_BuildingsState))(OpenSHC::Game::Resources::RT_WOOD, 1,
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].owner);
                if (MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::buildingIsAccessible,
                        (&DAT_BuildingsState))(stockpile, 1)
                    != 0) {
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetID_OR_targetBuildingID
                        = (short)stockpile;
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetUID
                        = DAT_BuildingsState.buildings[stockpile].uid;
                    if (!MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setDestinationForUnit,
                            (&DAT_UnitsState))(DAT_CurrentUnitSlotID,
                            DAT_BuildingsState.buildings[stockpile].buildingEntryX,
                            DAT_BuildingsState.buildings[stockpile].buildingEntryY, 0)) {
                        return;
                    }
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.fletcher
                        = OpenSHC::Map::Units::States::USF_GOING_TO_GET_SUPPLIES;
                    return;
                }
                if (MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setWorkplaceBuildingEntryAsTarget,
                        (&DAT_UnitsState))(DAT_CurrentUnitSlotID, 1)) {
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.fletcher
                        = OpenSHC::Map::Units::States::USF_GOING_TO_WORKPLACE;
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded
                        = OpenSHC::Map::Units::Pathfinding::DNE_DESTINATION_NEEDED;
                    return;
                }
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].logicalState
                    = OpenSHC::Map::Units::ULS_REMOVE;
                return;
            }
            MACRO_CALL_MEMBER(
                OpenSHC::Map::Buildings::BuildingsState_Func::addResourceToStockpile, (&DAT_BuildingsState))(
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetID_OR_targetBuildingID,
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetUID,
                OpenSHC::Game::Resources::RT_WOOD, -1, 48, 1);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].resourceToDeposit = 1;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker = 0;
            if (!MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setWorkplaceBuildingEntryAsTarget,
                    (&DAT_UnitsState))(DAT_CurrentUnitSlotID, 1)) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].logicalState
                    = OpenSHC::Map::Units::ULS_REMOVE;
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.fletcher
                = OpenSHC::Map::Units::States::USF_RETURNING_WITH_SUPPLIES;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded
                = OpenSHC::Map::Units::Pathfinding::DNE_DESTINATION_NEEDED;
            return;
        } else if (state == OpenSHC::Map::Units::States::USF_RETURNING_WITH_SUPPLIES) {
            // bringing the wood to the workshop
            MACRO_CALL(OpenSHC::Map::Units_Func::IncrementAndOptionalUpdateAVValueRelated)(
                DAT_CurrentUnitSlotID, FALSE);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 129;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 16;
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded
                != OpenSHC::Map::Units::Pathfinding::DNE_DESTINATION_HAS_BEEN_SET) {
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
            if (!MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::hasUnitReachedDestination,
                    (&DAT_UnitsState))(DAT_CurrentUnitSlotID)) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber = 0;
            MACRO_CALL_MEMBER(
                OpenSHC::Map::Buildings::BuildingsState_Func::addResourceToStockpile, (&DAT_BuildingsState))(
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].workplaceBuildingID_1,
                DAT_BuildingsState
                    .buildings[DAT_UnitsState.units[DAT_CurrentUnitSlotID].workplaceBuildingID_1]
                    .uid,
                OpenSHC::Game::Resources::RT_WOOD, 1, 48, 1);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].resourceToDeposit = 0;
            if (DAT_BuildingsState
                    .buildings[DAT_UnitsState.units[DAT_CurrentUnitSlotID].workplaceBuildingID_1]
                    .resources[OpenSHC::Game::Resources::RT_WOOD]
                >= DAT_UnitsState.units[DAT_CurrentUnitSlotID].poleturner_spearOrPike) {
                DAT_BuildingsState
                    .buildings[DAT_UnitsState.units[DAT_CurrentUnitSlotID].workplaceBuildingID_1]
                    .producedItemTypeNext
                    = DAT_BuildingsState
                          .buildings[DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                                  .workplaceBuildingID_1]
                          .producedItemType;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.fletcher
                    = OpenSHC::Map::Units::States::USF_WORKING_5;
                MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::commitUnitLocation, (&DAT_UnitsState))(
                    DAT_CurrentUnitSlotID);
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker = 0;
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.fletcher
                = OpenSHC::Map::Units::States::USF_WAITING;
        } else if (state == OpenSHC::Map::Units::States::USF_GOING_TO_WORKPLACE) {
            // walking to the workshop
            MACRO_CALL(OpenSHC::Map::Units_Func::IncrementAndOptionalUpdateAVValueRelated)(
                DAT_CurrentUnitSlotID, FALSE);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 1;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 16;
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded
                == OpenSHC::Map::Units::Pathfinding::DNE_DESTINATION_NEEDED) {
                if (MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setDestinationForUnit, (&DAT_UnitsState))(
                        DAT_CurrentUnitSlotID,
                        DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetX_2,
                        DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetY_2, 0)) {
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded
                        = OpenSHC::Map::Units::Pathfinding::DNE_DESTINATION_HAS_BEEN_SET;
                } else {
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded
                        = OpenSHC::Map::Units::Pathfinding::DNE_FLETCHER_SPECIFIC_COUNTDOWN;
                }
            } else if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded > 1) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded--;
            }
            if (!MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::hasUnitReachedDestination,
                    (&DAT_UnitsState))(DAT_CurrentUnitSlotID)) {
                return;
            }
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded
                != OpenSHC::Map::Units::Pathfinding::DNE_DESTINATION_HAS_BEEN_SET) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.fletcher
                = OpenSHC::Map::Units::States::USF_WAITING;
        } else if (state == OpenSHC::Map::Units::States::USF_WORKING_4) {
            // the weapon is finished
            MACRO_CALL(OpenSHC::Map::Units_Func::IncrementAndOptionalUpdateAVValueRelated)(
                DAT_CurrentUnitSlotID, FALSE);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x2ac = 1;
            if (MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::updateBuildingSignpostCounter,
                    (&DAT_BuildingsState))(
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].workplaceBuildingID_1, 1)
                == 0) {
                return;
            }
            MACRO_CALL_MEMBER(
                OpenSHC::Map::Buildings::BuildingsState_Func::updateBuildingSignpostCounter, (&DAT_BuildingsState))(
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].workplaceBuildingID_1, 0);
            MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::resetUnitMovementState, (&DAT_UnitsState))(
                DAT_CurrentUnitSlotID);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.fletcher
                = OpenSHC::Map::Units::States::USF_AWAITING_STORE_SPACE;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].resourceToDeposit = (short)MACRO_CALL(
                OpenSHC::Map::Units_Func::ComputeGoodsProduced)(DAT_CurrentUnitSlotID, 1, TRUE);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x58 = 1;
        } else if (state == OpenSHC::Map::Units::States::USF_WORKING_5) {
            // carving
            MACRO_CALL(OpenSHC::Map::Units_Func::IncrementAndOptionalUpdateAVValueRelated)(
                DAT_CurrentUnitSlotID, FALSE);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x2ac = 1;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker++;
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker < 30) {
                MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::updateBuildingSignpostCounter,
                    (&DAT_BuildingsState))(
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].workplaceBuildingID_1, 3);
                return;
            }
            int const workshop = DAT_UnitsState.units[DAT_CurrentUnitSlotID].workplaceBuildingID_1;
            if (MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::getBuildingResourceAmountByUid,
                    (&DAT_BuildingsState))(
                    workshop, DAT_BuildingsState.buildings[workshop].uid, OpenSHC::Game::Resources::RT_WOOD)
                > 0) {
                DAT_BuildingsState.buildings[workshop].resources[OpenSHC::Game::Resources::RT_WOOD] = 0;
                MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::updateBuildingSignpostCounter,
                    (&DAT_BuildingsState))(workshop, 2);
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker = 0;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.fletcher
                    = OpenSHC::Map::Units::States::USF_WORKING_4;
                return;
            }
            MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::resetUnitMovementState, (&DAT_UnitsState))(
                DAT_CurrentUnitSlotID);
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.fletcher
                = OpenSHC::Map::Units::States::USF_WAITING;
        } else if (state == OpenSHC::Map::Units::States::USF_AWAITING_STORE_SPACE) {
            // leaving the workshop with the weapon
            // a ternary: the original picks the offset without a branch
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset
                = DAT_BuildingsState
                        .buildings[DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                                .workplaceBuildingID_1]
                        .producedItemTypeNext
                    != OpenSHC::Game::Resources::RT_BOW
                ? 385
                : 257;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 16;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x2ac = 1;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker++;
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker <= 10) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker = 0;
            int const armory = MACRO_CALL_MEMBER(
                OpenSHC::Map::Buildings::BuildingsState_Func::getArmoryWithSpaceLeft, (&DAT_BuildingsState))(0,
                DAT_BuildingsState
                    .buildings[DAT_UnitsState.units[DAT_CurrentUnitSlotID].workplaceBuildingID_1]
                    .producedItemTypeNext,
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].owner,
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].resourceToDeposit);
            if (armory == 0
                && DAT_UnitsState.units[DAT_CurrentUnitSlotID].owner
                    == DAT_GameSynchronyState.currentPlayerSlotID) {
                MACRO_CALL(OpenSHC::Map::Units_Func::PlayArmoryIsFullWarning)();
            }
            if (MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::buildingIsAccessible,
                    (&DAT_BuildingsState))(armory, 1)
                == 0) {
                return;
            }
            if (!MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setDestinationForUnit, (&DAT_UnitsState))(
                    DAT_CurrentUnitSlotID, DAT_BuildingsState.buildings[armory].buildingEntryX,
                    DAT_BuildingsState.buildings[armory].buildingEntryY, 0)) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetID_OR_targetBuildingID
                = (short)armory;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetUID
                = DAT_BuildingsState.buildings[armory].uid;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.fletcher
                = OpenSHC::Map::Units::States::USF_TAKING_GOODS_TO_STORE;
        } else if (state == OpenSHC::Map::Units::States::USF_TAKING_GOODS_TO_STORE) {
            // carrying the weapon to the armory
            MACRO_CALL(OpenSHC::Map::Units_Func::IncrementAndOptionalUpdateAVValueRelated)(
                DAT_CurrentUnitSlotID, FALSE);
            // a ternary: the original picks the offset without a branch
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset
                = DAT_BuildingsState
                        .buildings[DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                                .workplaceBuildingID_1]
                        .producedItemTypeNext
                    != OpenSHC::Game::Resources::RT_BOW
                ? 385
                : 257;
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
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].resourceToDeposit != 0) {
                if (MACRO_CALL_MEMBER(
                        OpenSHC::Map::Buildings::BuildingsState_Func::getArmoryWithSpaceLeft, (&DAT_BuildingsState))(
                        DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetID_OR_targetBuildingID,
                        DAT_BuildingsState
                            .buildings[DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                                    .workplaceBuildingID_1]
                            .producedItemTypeNext,
                        DAT_UnitsState.units[DAT_CurrentUnitSlotID].owner, 1)
                    != 0) {
                    MACRO_CALL_MEMBER(
                        OpenSHC::Map::Buildings::BuildingsState_Func::addResourceToStockpile, (&DAT_BuildingsState))(
                        DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetID_OR_targetBuildingID,
                        DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetUID,
                        (OpenSHC::Game::Resources::ResourceType)DAT_BuildingsState
                            .buildings[DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                                    .workplaceBuildingID_1]
                            .producedItemTypeNext,
                        1, 50, 1);
                    DAT_GameSynchronyState.finalResults
                        .finalWeaponsProduced[DAT_UnitsState.units[DAT_CurrentUnitSlotID].owner]++;
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].resourceToDeposit--;
                    MACRO_CALL_MEMBER(OpenSHC::Audio::SFX::SFXState_Func::playSFXAtLocation, (&DAT_SFXState))(
                        DAT_UnitsState.units[DAT_CurrentUnitSlotID].x,
                        DAT_UnitsState.units[DAT_CurrentUnitSlotID].y,
                        OpenSHC::DE::SHCDE::FX_STOCK_WEAPON);
                } else {
                    int const armory
                        = MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::getArmoryWithSpaceLeft,
                            (&DAT_BuildingsState))(0,
                            DAT_BuildingsState
                                .buildings[DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                                        .workplaceBuildingID_1]
                                .producedItemTypeNext,
                            DAT_UnitsState.units[DAT_CurrentUnitSlotID].owner,
                            DAT_UnitsState.units[DAT_CurrentUnitSlotID].resourceToDeposit);
                    if (MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::buildingIsAccessible,
                            (&DAT_BuildingsState))(armory, 1)
                        != 0) {
                        DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetID_OR_targetBuildingID
                            = (short)armory;
                        DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetUID
                            = DAT_BuildingsState.buildings[armory].uid;
                        MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setDestinationForUnit,
                            (&DAT_UnitsState))(DAT_CurrentUnitSlotID,
                            DAT_BuildingsState.buildings[armory].buildingEntryX,
                            DAT_BuildingsState.buildings[armory].buildingEntryY, 0);
                    } else {
                        DAT_UnitsState.units[DAT_CurrentUnitSlotID].resourceToDeposit = 0;
                    }
                }
            }
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].resourceToDeposit > 0) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].destinationNeeded
                = OpenSHC::Map::Units::Pathfinding::DNE_DESTINATION_NEEDED;
            MACRO_CALL(OpenSHC::Map::Units_Func::IncrementAndOptionalUpdateAVValueRelated)(
                DAT_CurrentUnitSlotID, TRUE);
            if (MACRO_CALL(OpenSHC::Map::Units_Func::ConsiderHavingABreakNowUnk)(
                    DAT_CurrentUnitSlotID, OpenSHC::Map::Units::States::US_STATE_3Unk)) {
                return;
            }
            // a crossbow needs three pieces of wood, a bow two
            // a ternary: the original picks the amount without a branch
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].poleturner_spearOrPike
                = DAT_BuildingsState
                        .buildings[DAT_UnitsState.units[DAT_CurrentUnitSlotID]
                                .workplaceBuildingID_1]
                        .producedItemType
                    != OpenSHC::Game::Resources::RT_BOW
                ? 3
                : 2;
            int const stockpile = MACRO_CALL_MEMBER(
                OpenSHC::Map::Buildings::BuildingsState_Func::getStorageBuildingForResourceTypeAndAmount,
                (&DAT_BuildingsState))(OpenSHC::Game::Resources::RT_WOOD, 1,
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].owner);
            if (MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::buildingIsAccessible,
                    (&DAT_BuildingsState))(stockpile, 1)
                != 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetID_OR_targetBuildingID
                    = (short)stockpile;
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].targetUID
                    = DAT_BuildingsState.buildings[stockpile].uid;
                if (MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setDestinationForUnit, (&DAT_UnitsState))(
                        DAT_CurrentUnitSlotID,
                        DAT_BuildingsState.buildings[stockpile].buildingEntryX,
                        DAT_BuildingsState.buildings[stockpile].buildingEntryY, 0)) {
                    DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.fletcher
                        = OpenSHC::Map::Units::States::USF_GOING_TO_GET_SUPPLIES;
                }
            }
            if (MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setWorkplaceBuildingEntryAsTarget,
                    (&DAT_UnitsState))(DAT_CurrentUnitSlotID, 1)) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.fletcher
                    = OpenSHC::Map::Units::States::USF_GOING_TO_WORKPLACE;
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].logicalState
                = OpenSHC::Map::Units::ULS_REMOVE;
        } else if (state == OpenSHC::Map::Units::States::US_UNKNOWN_121) {
            // a ternary: the original picks the offset without a branch
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset
                = DAT_UnitsState.units[DAT_CurrentUnitSlotID].resourceToDeposit != 0 ? 129 : 1;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 16;
            MACRO_CALL(OpenSHC::Map::Units_Func::SetRestingForUnit)(DAT_CurrentUnitSlotID);
        } else if (state == OpenSHC::Map::Units::States::USF_WAITING_OR_RESTING) {
            // idling in the workshop
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSpeed = 5;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x2ac = 1;
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].substate == 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                    = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.field_0x41e4
                          [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
            } else if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].substate == 1) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                    = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.field_0x4208
                          [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
            } else if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].substate == 2) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                    = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.field_0x4234
                          [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
            } else if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].substate == 3) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                    = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.field_0x4260
                          [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
            } else if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].substate == 4) {
                // substates 4 to 6 read the tables of 1 and 2 again: the original tests for each
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                    = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.field_0x4208
                          [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
            } else if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].substate == 5) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                    = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.field_0x4234
                          [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
            } else if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].substate == 6) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                    = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.field_0x4208
                          [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
            } else {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                    = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.field_0x4260
                          [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
            }
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame <= 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber = 513;
                DAT_UnitHasBecomeIdle = 1;
            } else {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber
                    = DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame + 512;
            }
            int const idle = DAT_UnitHasBecomeIdle;
            if (MACRO_CALL(OpenSHC::Map::Units_Func::SetStateToFreetimeWalking)(
                    DAT_CurrentUnitSlotID, idle, 8)) {
                return;
            }
            if (idle == 0) {
                return;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].substate
                = SEC_RNG.currentNumber2 & 7;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.fletcher
                = OpenSHC::Map::Units::States::USF_WAITING;
        } else if (state == OpenSHC::Map::Units::States::US_UNKNOWN_108) {
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].stateBasedSpeed = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSheetFrameOffset = 1;
        } else if (state == OpenSHC::Map::Units::States::US_DEATH_01) {
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].facingDirection = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSpeed = 2;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.ANIM_Worker_Shared1
                      [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame <= 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber = 552;
                DAT_UnitHasBecomeIdle = 1;
            } else {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber
                    = DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame + 528;
            }
            if (DAT_UnitHasBecomeIdle != 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.generic
                    = OpenSHC::Map::Units::States::US_DISAPPEAR;
            }
        } else if (MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::checkIfCitizenUnitIsAliveBasedOnState,
                       (&DAT_UnitsState))(DAT_CurrentUnitSlotID)) {
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].facingDirection = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationSpeed = 2;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].field_0x30_animRelated = 0;
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame
                = DAT_UnitPropertiesDefinedData.Frames_Shared_UnitClimbingUp.ANIM_Worker_Shared1
                      [DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationCycleNumber];
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame <= 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber = 576;
                DAT_UnitHasBecomeIdle = 1;
            } else {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].gfxNumber
                    = DAT_UnitsState.units[DAT_CurrentUnitSlotID].animationFrame + 552;
            }
            if (DAT_UnitHasBecomeIdle != 0) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.generic
                    = OpenSHC::Map::Units::States::US_DISAPPEAR;
            }
        } else if (state == OpenSHC::Map::Units::States::US_DISAPPEAR) {
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].disappearFadeAlphaCountdown++;
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].disappearFadeAlphaCountdown > 32) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].disappearFadeAlphaCountdown = 32;
            }
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker++;
            if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].updateTickTracker > 32) {
                DAT_UnitsState.units[DAT_CurrentUnitSlotID].logicalState
                    = OpenSHC::Map::Units::ULS_REMOVE;
                if (DAT_UnitsState.units[DAT_CurrentUnitSlotID].killedFlagUnk == 0) {
                    MACRO_CALL_MEMBER(OpenSHC::Game::GameStateStructures_Func::setLastEncounteredTroopUnit,
                        (&DAT_GameState))(DAT_UnitsState.units[DAT_CurrentUnitSlotID].owner,
                        DAT_CurrentUnitSlotID);
                }
            }
            DAT_BuildingsState
                .buildings[DAT_UnitsState.units[DAT_CurrentUnitSlotID].workplaceBuildingID_1]
                .idleTimerUnk = 4000;
        } else {
            DAT_UnitsState.units[DAT_CurrentUnitSlotID].state.fletcher
                = OpenSHC::Map::Units::States::USF_WAITING;
            MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::makeUnitStopWalkingByClearingPathProgressState,
                (&DAT_UnitsState))(DAT_CurrentUnitSlotID);
        }
    }

}
}
