#include "../TroopValueState.func.hpp"

#include "OpenSHC/Map.func.hpp"
#include "OpenSHC/Map/Navigation/DirectionAlgorithmState.func.hpp"
#include "OpenSHC/Map/Navigation/PathFindingState.func.hpp"
#include "OpenSHC/Map/Units/TribesState.func.hpp"
#include "OpenSHC/Game/Player/Enums/BuildingEntryInfoEnum.hpp"
#include "OpenSHC/Map/Buildings/BuildingType.hpp"
#include "OpenSHC/Map/Buildings/BuildingTypeShort.hpp"
#include "OpenSHC/Map/Units/Behavior/UnitStanceEnum.hpp"
#include "OpenSHC/Map/Units/Instructions/UnitMatchSpeedEnum.hpp"
#include "OpenSHC/Map/Units/SomeTribeBehaviorType.hpp"
#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_DirectionAlgorithmState.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_TribesState.hpp"
#include "OpenSHC/Globals/DAT_TroopValueState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

namespace OpenSHC {
namespace Map {
    namespace Units {

        using Map::Buildings::BuildingType;
        using Map::Buildings::BuildingTypeShort;
        using Map::Units::SomeTribeBehaviorType;
        using Map::Units::Behavior::UnitStanceEnum;
        using Map::Units::Instructions::UnitMatchSpeedEnum;
        using WindowsHelper::Enums::BOOLEnum;

        // FUNCTION: STRONGHOLDCRUSADER 0x0051D7F0
        void TroopValueState::updateTribeBehaviorBasedOnBehaviorType(int tribeID)
        {
            short const tribeWave = DAT_TribesState.tribes[tribeID].attackWave;
            if (tribeWave && tribeWave < DAT_TroopValueState.attackInfo.index) {
                DAT_TribesState.tribes[tribeID].attackWave
                    = (short)DAT_TroopValueState.attackInfo.index;
            }
            int const attackWave = DAT_TribesState.tribes[tribeID].attackWave;
            DAT_TroopValueState.attackInfo.nof_tribes[attackWave]++;
            if (DAT_TribesState.tribes[tribeID].percentageMovingUnk <= 0) {
                DAT_TroopValueState.attackInfo.unknownByteArray02[attackWave]++;
            }
            int const behaviorType = DAT_TribesState.tribes[tribeID].tribeBehaviorType;
            DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter++;
            // through a reference: read directly, the counter is reused from the increment instead of read back
            Tribe const& tribe = DAT_TribesState.tribes[tribeID];
            short const updateCounter = tribe.unknownAttackRelatedUpdateCounter;
            DAT_TribesState.tribes[tribeID].field_0x2ae = 0;
            switch (behaviorType) {
            case Map::Units::STBT_3:
                if (MACRO_CALL_MEMBER(
                        Map::Units::TribesState_Func::stopTribeMovementAndCheckIdle, (&DAT_TribesState))(tribeID)) {
                    int const signpost
                        = DAT_TroopValueState.attackInfo
                              .unknownSignpostRelatedArray[DAT_TribesState.tribes[tribeID].attackWave];
                    // a reference as well: as a copy, the index and the signpost trade registers
                    short const& destinationIndex = tribe.someIndex;
                    MACRO_CALL_MEMBER(Map::Units::TribesState_Func::giveTribeMoveInstruction, (&DAT_TribesState))(
                        tribeID,
                        DAT_GameState.mapAndTime.unitMoveDestinationXYPairs[signpost][destinationIndex].x,
                        DAT_GameState.mapAndTime.unitMoveDestinationXYPairs[signpost][destinationIndex].y, 0,
                        0, Map::Units::Instructions::UMSE_0);
                    DAT_TribesState.tribes[tribeID].tribeBehaviorType = Map::Units::STBT_4;
                }
                return;
            case Map::Units::STBT_4:
            case Map::Units::STBT_6:
                return;
            case Map::Units::STBT_5:
                if (updateCounter >= DAT_TribesState.tribes[tribeID].someUpdateUpperLimit) {
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    MACRO_CALL_MEMBER(Map::Units::TribesState_Func::giveTribeMoveInstruction, (&DAT_TribesState))(
                        tribeID,
                        DAT_GameState.mapAndTime
                            .somePairArray[DAT_TribesState.tribes[tribeID].someIndex]
                            .x,
                        DAT_GameState.mapAndTime
                            .somePairArray[DAT_TribesState.tribes[tribeID].someIndex]
                            .y,
                        0, 0, Map::Units::Instructions::UMSE_0);
                    DAT_TribesState.tribes[tribeID].tribeBehaviorType = Map::Units::STBT_6;
                }
                return;
            case Map::Units::STBT_7:
                if (updateCounter >= DAT_TribesState.tribes[tribeID].someUpdateUpperLimit) {
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    int vector = 0;
                    for (; vector < 49; ++vector) {
                        if (DAT_GameState.mapAndTime
                                .attackVectors[DAT_GameSynchronyState.currentPlayerSlotID][vector]
                                .tribeID
                            == 0) {
                            DAT_GameState.mapAndTime
                                .attackVectors[DAT_GameSynchronyState.currentPlayerSlotID][vector]
                                .tribeID = tribeID;
                            break;
                        }
                    }
                    MACRO_CALL_MEMBER(Map::Units::TribesState_Func::giveTribeMoveInstruction, (&DAT_TribesState))(
                        tribeID,
                        DAT_GameState.mapAndTime
                            .attackVectors[DAT_GameSynchronyState.currentPlayerSlotID][vector]
                            .x,
                        DAT_GameState.mapAndTime
                            .attackVectors[DAT_GameSynchronyState.currentPlayerSlotID][vector]
                            .y,
                        0, 0, Map::Units::Instructions::UMSE_0);
                    DAT_TribesState.tribes[tribeID].tribeBehaviorType = Map::Units::STBT_8;
                }
                return;
            case Map::Units::STBT_8:
                if (DAT_UnitsState.units[DAT_TribesState.tribes[tribeID].selectionTargetUnitID]
                        .totalSizeOfPathPlan
                    < 25) {
                    DAT_TribesState.tribes[tribeID].unitStance = Map::Units::Behavior::USE_AGGRESSIVE;
                }
                return;
            case Map::Units::STBT_1:
                if (updateCounter >= 30) {
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    if (MACRO_CALL_MEMBER(Map::Units::TribesState_Func::isTribeUnitBlockedByOtherUnit,
                            (&DAT_TribesState))(tribeID)) {
                        MACRO_CALL_MEMBER(
                            Map::Units::TribesState_Func::moveTribeToNearbyClearTile, (&DAT_TribesState))(tribeID);
                    }
                }
                return;
            case Map::Units::STBT_0x3f2:
                DAT_TribesState.tribes[tribeID].unitStance = Map::Units::Behavior::USE_STAND_GROUND;
                if (DAT_TribesState.tribes[tribeID].someUpdateUpperLimit
                    && updateCounter >= DAT_TribesState.tribes[tribeID].someUpdateUpperLimit) {
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    DAT_TribesState.tribes[tribeID].someUpdateUpperLimit = 0;
                    MACRO_CALL_MEMBER(Map::Units::TribesState_Func::assignAttackTargetsForTribe, (&DAT_TribesState))(
                        tribeID, Map::Units::STBT_0x3f2);
                }
                return;
            case Map::Units::STBT_0x3ff:
                if (updateCounter >= DAT_TribesState.tribes[tribeID].someUpdateUpperLimit) {
                    int const signpost
                        = DAT_TroopValueState.attackInfo.unknownSignpostRelatedArray[attackWave];
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    MACRO_CALL_MEMBER(Map::Units::TribesState_Func::giveTribeMoveInstruction, (&DAT_TribesState))(
                        tribeID, DAT_GameState.mapAndTime.signpostsMapEdge[signpost][0].x,
                        DAT_GameState.mapAndTime.signpostsMapEdge[signpost][0].y, 0, 0,
                        Map::Units::Instructions::UMSE_0);
                    DAT_TribesState.tribes[tribeID].tribeBehaviorType = Map::Units::STBT_0x400;
                }
                return;
            case Map::Units::STBT_0x3f6:
                DAT_TribesState.tribes[tribeID].unitStance = Map::Units::Behavior::USE_STAND_GROUND;
                if (DAT_TribesState.tribes[tribeID].someUpdateUpperLimit
                    && updateCounter >= DAT_TribesState.tribes[tribeID].someUpdateUpperLimit) {
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    DAT_TribesState.tribes[tribeID].someUpdateUpperLimit = 0;
                    MACRO_CALL_MEMBER(Map::Units::TribesState_Func::assignAttackTargetsForTribe, (&DAT_TribesState))(
                        tribeID, Map::Units::STBT_0x3f6);
                }
                return;
            case Map::Units::STBT_0x413:
                DAT_TribesState.tribes[tribeID].unitStance = Map::Units::Behavior::USE_STAND_GROUND;
                if (DAT_TribesState.tribes[tribeID].someUpdateUpperLimit
                    && updateCounter >= DAT_TribesState.tribes[tribeID].someUpdateUpperLimit) {
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    DAT_TribesState.tribes[tribeID].someUpdateUpperLimit = 0;
                    MACRO_CALL_MEMBER(Map::Units::TribesState_Func::assignAttackTargetsForTribe, (&DAT_TribesState))(
                        tribeID, Map::Units::STBT_0x413);
                }
                return;
            case Map::Units::STBT_0x414:
                DAT_TribesState.tribes[tribeID].unitStance = Map::Units::Behavior::USE_STAND_GROUND;
                if (DAT_TribesState.tribes[tribeID].someUpdateUpperLimit
                    && updateCounter >= DAT_TribesState.tribes[tribeID].someUpdateUpperLimit) {
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    DAT_TribesState.tribes[tribeID].someUpdateUpperLimit = 0;
                    MACRO_CALL_MEMBER(Map::Units::TribesState_Func::assignAttackTargetsForTribe, (&DAT_TribesState))(
                        tribeID, Map::Units::STBT_0x414);
                }
                return;
            case Map::Units::STBT_0x3f5:
                DAT_TribesState.tribes[tribeID].unitStance = Map::Units::Behavior::USE_STAND_GROUND;
                if (DAT_TribesState.tribes[tribeID].someUpdateUpperLimit
                    && updateCounter >= DAT_TribesState.tribes[tribeID].someUpdateUpperLimit) {
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    DAT_TribesState.tribes[tribeID].someUpdateUpperLimit = 0;
                    MACRO_CALL_MEMBER(Map::Units::TribesState_Func::assignAttackTargetsForTribe, (&DAT_TribesState))(
                        tribeID, Map::Units::STBT_0x3f5);
                }
                return;
            case Map::Units::STBT_0x3fb:
                if (DAT_TribesState.tribes[tribeID].someUpdateUpperLimit
                    && updateCounter >= DAT_TribesState.tribes[tribeID].someUpdateUpperLimit) {
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    DAT_TribesState.tribes[tribeID].someUpdateUpperLimit = 0;
                    DAT_TribesState.tribes[tribeID].unitStance = Map::Units::Behavior::USE_AGGRESSIVE;
                    MACRO_CALL_MEMBER(Map::Units::TribesState_Func::assignAttackTargetsForTribe, (&DAT_TribesState))(
                        tribeID, Map::Units::STBT_0x3fb);
                }
                return;
            case Map::Units::STBT_0x401:
                DAT_TribesState.tribes[tribeID].unitStance = Map::Units::Behavior::USE_AGGRESSIVE;
                if (MACRO_CALL_MEMBER(
                        Map::Units::TribesState_Func::allUnitsReachedTheirDestination, (&DAT_TribesState))(tribeID)) {
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::buildRallyPointsFromSiegeUnits, this)(tribeID);
                    short const rallyPointCount = DAT_TribesState.tribes[tribeID].rallyPointCount;
                    int rallyPoint = DAT_TribesState.tribes[tribeID].currentRallyPointIndex + 1;
                    if (rallyPoint >= rallyPointCount) {
                        rallyPoint = 0;
                    }
                    int const rallyX = DAT_TribesState.tribes[tribeID].rallyPointArray[rallyPoint][0];
                    int const rallyY = DAT_TribesState.tribes[tribeID].rallyPointArray[rallyPoint][1];
                    DAT_TribesState.tribes[tribeID].currentRallyPointIndex = (short)rallyPoint;
                    if (rallyPointCount > 1
                        && DAT_UnitsState
                                .units[DAT_TribesState.tribes[tribeID].selectionTargetUnitID]
                                .closestEnemyMicroDistance
                            > 96) {
                        MACRO_CALL_MEMBER(Map::Units::TribesState_Func::giveTribeMoveInstruction, (&DAT_TribesState))(
                            tribeID, rallyX, rallyY, 0, 0, Map::Units::Instructions::UMSE_0);
                    }
                }
                return;
            case Map::Units::STBT_0x3fe:
                DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                DAT_TribesState.tribes[tribeID].someUpdateUpperLimit = 0;
                DAT_TribesState.tribes[tribeID].unitStance = Map::Units::Behavior::USE_AGGRESSIVE;
                return;
            case Map::Units::STBT_0x3fd:
                if (DAT_TribesState.tribes[tribeID].someUpdateUpperLimit
                    && updateCounter >= DAT_TribesState.tribes[tribeID].someUpdateUpperLimit) {
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    DAT_TribesState.tribes[tribeID].someUpdateUpperLimit = 0;
                    MACRO_CALL_MEMBER(Map::Units::TribesState_Func::assignAttackTargetsForTribe, (&DAT_TribesState))(
                        tribeID, Map::Units::STBT_0x3fd);
                }
                return;
            case Map::Units::STBT_0x416:
                if (DAT_TribesState.tribes[tribeID].someUpdateUpperLimit
                    && updateCounter >= DAT_TribesState.tribes[tribeID].someUpdateUpperLimit
                    && MACRO_CALL_MEMBER(
                        Map::Units::TribesState_Func::stopTribeMovementAndCheckIdle, (&DAT_TribesState))(tribeID)) {
                    int const keep
                        = DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                              .buildingEntryInfos[Game::Player::Enums::BEIE_KEEP]
                              .id;
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    DAT_TribesState.tribes[tribeID].someUpdateUpperLimit = 0;
                    if (keep <= 0) {
                        return;
                    }
                    int x;
                    int y;
                    BuildingTypeShort const keepType = DAT_BuildingsState.buildings[keep].buildingType;
                    if (keepType == Map::Buildings::BT_MANORHOUSE) {
                        x = DAT_BuildingsState.buildings[keep].x + 3;
                        y = DAT_BuildingsState.buildings[keep].y + 8;
                    } else if (keepType == Map::Buildings::BT_STONEKEEP) {
                        x = DAT_BuildingsState.buildings[keep].x + 3;
                        y = DAT_BuildingsState.buildings[keep].y + 3;
                    } else if (keepType == Map::Buildings::BT_STRONGHOLD) {
                        x = DAT_BuildingsState.buildings[keep].x + 3;
                        y = DAT_BuildingsState.buildings[keep].y + 3;
                    } else if (keepType == Map::Buildings::BT_KEEPFOUR) {
                        x = DAT_BuildingsState.buildings[keep].x + 4;
                        y = DAT_BuildingsState.buildings[keep].y + 4;
                    } else if (keepType == Map::Buildings::BT_KEEPFIVE) {
                        x = DAT_BuildingsState.buildings[keep].x + 5;
                        y = DAT_BuildingsState.buildings[keep].y + 5;
                    } else {
                        return;
                    }
                    MACRO_CALL_MEMBER(Map::Units::TribesState_Func::giveTribeMoveInstruction, (&DAT_TribesState))(
                        tribeID, x, y, 0, 0, Map::Units::Instructions::UMSE_0);
                    DAT_TribesState.tribes[tribeID].unitStance = Map::Units::Behavior::USE_AGGRESSIVE;
                }
                return;
            case Map::Units::STBT_0x3f8:
                if (DAT_TribesState.tribes[tribeID].someUpdateUpperLimit
                    && updateCounter >= DAT_TribesState.tribes[tribeID].someUpdateUpperLimit) {
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    DAT_TribesState.tribes[tribeID].someUpdateUpperLimit = 0;
                    MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::calculateHigh2ClostestToTribeTargetUnit, this)(
                        tribeID);
                    MACRO_CALL_MEMBER(Map::Units::TribesState_Func::giveTribeMoveInstruction, (&DAT_TribesState))(
                        tribeID, this->x, this->y, 0, 0, Map::Units::Instructions::UMSE_0);
                }
                return;
            case Map::Units::STBT_0x3f9:
                if (DAT_TribesState.tribes[tribeID].someUpdateUpperLimit
                    && updateCounter >= DAT_TribesState.tribes[tribeID].someUpdateUpperLimit) {
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    DAT_TribesState.tribes[tribeID].someUpdateUpperLimit = 0;
                    MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::calculateArch2ClosestToTribeTargetUnit, this)(
                        tribeID);
                    MACRO_CALL_MEMBER(Map::Units::TribesState_Func::giveTribeMoveInstruction, (&DAT_TribesState))(
                        tribeID, this->x, this->y, 0, 0, Map::Units::Instructions::UMSE_0);
                }
                return;
            case Map::Units::STBT_0x3f7:
                if (DAT_TribesState.tribes[tribeID].someUpdateUpperLimit
                    && updateCounter >= DAT_TribesState.tribes[tribeID].someUpdateUpperLimit) {
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    DAT_TribesState.tribes[tribeID].someUpdateUpperLimit = 0;
                    MACRO_CALL_MEMBER(Map::Units::TribesState_Func::assignAttackTargetsForTribe, (&DAT_TribesState))(
                        tribeID, Map::Units::STBT_0x3f7);
                }
                return;
            case Map::Units::STBT_0x418:
                if (updateCounter >= DAT_TribesState.tribes[tribeID].someUpdateUpperLimit) {
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    MACRO_CALL_MEMBER(
                        Map::Units::TroopValueState_Func::sendAttackingPatrolTribeToComputedDestination, this)(tribeID);
                }
                return;
            case Map::Units::STBT_0x41e:
                if (DAT_TribesState.tribes[tribeID].someUpdateUpperLimit
                    && updateCounter >= DAT_TribesState.tribes[tribeID].someUpdateUpperLimit) {
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    DAT_TribesState.tribes[tribeID].someUpdateUpperLimit = 0;
                    MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::moveTribeToReachableNearbyTile, this)(tribeID);
                }
                return;
            case Map::Units::STBT_0x419:
                if (DAT_TribesState.tribes[tribeID].someUpdateUpperLimit
                    && updateCounter >= DAT_TribesState.tribes[tribeID].someUpdateUpperLimit) {
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    DAT_TribesState.tribes[tribeID].someUpdateUpperLimit = 0;
                    MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::decideAndExecuteTribeAttackAction, this)(
                        tribeID);
                }
                return;
            case Map::Units::STBT_0x41a:
                if (DAT_TribesState.tribes[tribeID].someUpdateUpperLimit
                    && updateCounter >= DAT_TribesState.tribes[tribeID].someUpdateUpperLimit) {
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    DAT_TribesState.tribes[tribeID].someUpdateUpperLimit = 0;
                    MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::moveTribeToNearbyGatehouse, this)(tribeID);
                }
                return;
            case Map::Units::STBT_0x41b:
                if (DAT_TribesState.tribes[tribeID].someUpdateUpperLimit
                    && updateCounter >= DAT_TribesState.tribes[tribeID].someUpdateUpperLimit) {
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    DAT_TribesState.tribes[tribeID].someUpdateUpperLimit = 0;
                    MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::moveTowardsParticularUnits, this)(tribeID);
                }
                return;
            case Map::Units::STBT_0x3fc:
                if (DAT_TribesState.tribes[tribeID].someUpdateUpperLimit
                    && updateCounter >= DAT_TribesState.tribes[tribeID].someUpdateUpperLimit) {
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    DAT_TribesState.tribes[tribeID].someUpdateUpperLimit = 0;
                    DAT_TribesState.tribes[tribeID].unitStance
                        = (UnitStanceEnum)(DAT_TroopValueState.attackInfo.attackWaveRetargetCount > 2);
                    if (DAT_TribesState.tribes[tribeID].countdown2 <= 0) {
                        MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::claimArcherAttackPoint, this)(tribeID);
                    }
                }
                return;
            case Map::Units::STBT_0x412:
                if (DAT_TribesState.tribes[tribeID].someUpdateUpperLimit
                    && updateCounter >= DAT_TribesState.tribes[tribeID].someUpdateUpperLimit) {
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    DAT_TribesState.tribes[tribeID].someUpdateUpperLimit = 0;
                    if (DAT_TribesState.tribes[tribeID].countdown2 <= 0) {
                        if (!MACRO_CALL_MEMBER(
                                Map::Units::TroopValueState_Func::findTribeWithMoatAttackBehavior, this)()) {
                            MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::claimArcherAttackPoint, this)(tribeID);
                            return;
                        }
                        MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::assignTribeToSupportPoint, this)(
                            this->x, this->y, tribeID);
                    }
                }
                return;
            case Map::Units::STBT_0x406:
                if (updateCounter >= DAT_TribesState.tribes[tribeID].someUpdateUpperLimit) {
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::setRallyPointForLaddermenTribe, this)(tribeID);
                    if (DAT_TribesState.tribes[tribeID].countdown2 <= 0) {
                        MACRO_CALL_MEMBER(Map::Units::TribesState_Func::giveTribeMoveInstruction, (&DAT_TribesState))(
                            tribeID, DAT_TribesState.tribes[tribeID].rallyPointArray[0][0],
                            DAT_TribesState.tribes[tribeID].rallyPointArray[0][1], 0, 0,
                            Map::Units::Instructions::UMSE_0);
                    }
                }
                return;
            case Map::Units::STBT_0x3f3:
                if (DAT_TribesState.tribes[tribeID].someUpdateUpperLimit
                    && updateCounter >= DAT_TribesState.tribes[tribeID].someUpdateUpperLimit) {
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    DAT_TribesState.tribes[tribeID].someUpdateUpperLimit = 0;
                }
                return;
            case Map::Units::STBT_0x3f4:
                if (DAT_TribesState.tribes[tribeID].someUpdateUpperLimit
                    && updateCounter >= DAT_TribesState.tribes[tribeID].someUpdateUpperLimit) {
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    DAT_TribesState.tribes[tribeID].someUpdateUpperLimit = 0;
                    MACRO_CALL_MEMBER(Map::Units::TribesState_Func::assignAttackTargetsForTribe, (&DAT_TribesState))(
                        tribeID, Map::Units::STBT_0x3f4);
                }
                return;
            case Map::Units::STBT_0x411: {
                // The original falls back to the plain behaviour and stops here when the support tribe is gone.
                int const supportTribeID = DAT_TribesState.tribes[tribeID].supportTribeID;
                if (!supportTribeID
                    || DAT_TribesState.tribes[tribeID].uid2
                        != DAT_TribesState.tribes[supportTribeID].uid) {
                    DAT_TribesState.tribes[tribeID].tribeBehaviorType = Map::Units::STBT_1;
                    return;
                }
                if (updateCounter >= DAT_TribesState.tribes[tribeID].someUpdateUpperLimit) {
                    DAT_TribesState.tribes[tribeID].unknownAttackRelatedUpdateCounter = 0;
                    int const unitID = DAT_TribesState.tribes[supportTribeID].selectionTargetUnitID;
                    int const targetTile = MACRO_CALL_MEMBER(
                        Map::Navigation::PathFindingState_Func::pathFindingRelated, (&DAT_PathFindingState))(2,
                        DAT_UnitsState.units[unitID].x, DAT_UnitsState.units[unitID].y,
                        DAT_UnitsState.units[unitID].siegeTargetPlayerID);
                    if (targetTile > 0) {
                        int const y = DAT_ViewportRenderState.tileTranslationMatrix_YComponent[targetTile];
                        int const x = targetTile - DAT_ViewportRenderState.translationMatrix[y].addXgetTile;
                        MACRO_CALL_MEMBER(Map::Units::TribesState_Func::giveTribeMoveInstruction, (&DAT_TribesState))(
                            tribeID, x, y, 0, 0, Map::Units::Instructions::UMSE_0);
                        MACRO_CALL_MEMBER(
                            Map::Navigation::DirectionAlgorithmState_Func::calculatePreferredRelativeOrientation,
                            (&DAT_DirectionAlgorithmState))(
                            DAT_UnitsState.units[unitID].x, DAT_UnitsState.units[unitID].y, x, y);
                        DAT_TribesState.tribes[tribeID].orientation
                            = (short)DAT_DirectionAlgorithmState.orientation;
                    }
                }
                return;
            }
            case Map::Units::STBT_0x400:
                return;
            default:
                MACRO_CALL_MEMBER(Map::Units::TribesState_Func::updateTribeCombatStanceBehavior, (&DAT_TribesState))(
                    tribeID);
                return;
            }
        }

    }
}
}
