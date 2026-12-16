#include "../TroopValueState.func.hpp"

#include "OpenSHC/Game/GameStateStructures.func.hpp"
#include "OpenSHC/IO/LowLevelMemory.func.hpp"
#include "OpenSHC/Map.func.hpp"
#include "OpenSHC/Map/Navigation/PathFindingState.func.hpp"
#include "OpenSHC/Util/Timing/Stopwatch.func.hpp"

#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_LowLevelMemory.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_TroopValueState.hpp"
#include "OpenSHC/Globals/DAT_UnknownStopwatch.hpp"

namespace OpenSHC {
namespace Map {
    namespace Units {

        // FUNCTION: STRONGHOLDCRUSADER 0x005202B0
        void TroopValueState::aiRecomputeAttacks(int retryCount, int attackID)
        {
            int const playerID = DAT_TroopValueState.attackInfo.attackWavePlayerIDArray[attackID];
            MACRO_CALL_MEMBER(Util::Timing::Stopwatch_Func::start, (&DAT_UnknownStopwatch))();
            DAT_TroopValueState.attackInfo.playerInfo[playerID - 1].currentPlayerID_OR_attackedPlayerID_OR_one
                = DAT_GameSynchronyState.currentPlayerSlotID;
            MACRO_CALL_MEMBER(IO::LowLevelMemory_Func::fillMemory_ByteValue, (&DAT_LowLevelMemory))(
                sizeof(DAT_TileMapState.AIZoneLayer), 0, DAT_TileMapState.AIZoneLayer);
            MACRO_CALL_MEMBER(IO::LowLevelMemory_Func::fillMemory_ByteValue, (&DAT_LowLevelMemory))(
                sizeof(DAT_TileMapState.AIInfoLayer), 0, DAT_TileMapState.AIInfoLayer);
            MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::recountAttackTroopValue, this)(TRUE);
            MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::computeAttackWaveTroopComposition, this)();
            int const defaultSignpostTile = DAT_GameState.mapAndTime.signpostEntryData[0].tile;
            int signpostTile
                = DAT_GameState.mapAndTime
                      .signpostEntryData[DAT_TroopValueState.attackInfo.unknownSignpostRelatedArray[attackID]]
                      .tile;
            if (signpostTile <= 0) {
                DAT_TroopValueState.attackInfo.unknownSignpostRelatedArray[attackID] = 0;
                signpostTile = defaultSignpostTile;
            }
            MACRO_CALL_MEMBER(Map::Navigation::PathFindingState_Func::computeAIZoneLayer, (&DAT_PathFindingState))(
                DAT_GameSynchronyState.currentPlayerSlotID, 1,
                DAT_TileMapState.PathConnectionLayer[signpostTile]);
            MACRO_CALL_MEMBER(Map::Navigation::PathFindingState_Func::updateWalkLayerAndAIPathCostLayer,
                (&DAT_PathFindingState))(60, 0, 0, playerID);
            MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::initializeAttackZoneSearch, this)(attackID);
            MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::recomputeTargetedBuildingTilesArray, this)(
                DAT_TroopValueState.attackInfo.attacker);
            MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::recomputeAttackInfo, this)(
                DAT_TroopValueState.attackInfo.attacker,
                DAT_TroopValueState.attackInfo.playerInfo[playerID - 1]
                    .currentPlayerID_OR_attackedPlayerID_OR_one);
            MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::computeSiegeSpotScores, this)(
                DAT_GameSynchronyState.currentPlayerSlotID,
                DAT_TroopValueState.attackInfo.attacker);
            MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::setScale3, this)(TRUE, playerID);
            MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::setTown2, this)(TRUE, playerID);
            MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::countAvailablePeopleValueSlots, this)(TRUE);
            MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::countAvailableLordValueSlots, this)(TRUE);
            MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::setGate2, this)(TRUE, playerID);
            MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::setWide3, this)(TRUE, playerID);
            MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::setMoat3, this)(TRUE, playerID);
            MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::countAvailableHighValueSlots, this)(TRUE);
            MACRO_CALL_MEMBER(Map::Units::TroopValueState_Func::countAvailableArcherValueSlots, this)(TRUE);
            if (DAT_TroopValueState.attackInfo.attackVectorRecomputeThrottle <= 0) {
                MACRO_CALL_MEMBER(Game::GameStateStructures_Func::calculateAttackVectorsToCampFireOfPlayer,
                    (&DAT_GameState))(DAT_GameSynchronyState.currentPlayerSlotID);
                DAT_TroopValueState.attackInfo.attackVectorRecomputeThrottle = 1;
            }
            ++DAT_TroopValueState.attackInfo.attackVectorRecomputeThrottle;
            if (1 < DAT_TroopValueState.attackInfo.attackVectorRecomputeThrottle) {
                DAT_TroopValueState.attackInfo.attackVectorRecomputeThrottle = 0;
            }
            MACRO_CALL_MEMBER(Util::Timing::Stopwatch_Func::stop, (&DAT_UnknownStopwatch))();
        }

    }
}
}
