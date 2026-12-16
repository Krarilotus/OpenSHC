#include "../AICState.func.hpp"

#include "OpenSHC/IO/LowLevelMemory.func.hpp"
#include "OpenSHC/Map/Navigation/PathFindingState.func.hpp"

#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_LowLevelMemory.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_TroopValueState.hpp"

namespace OpenSHC {
namespace AI {

    // FUNCTION: STRONGHOLDCRUSADER 0x004CE1A0
    void AICState::recomputeAIZonerLayer()
    {
        DAT_TroopValueState.attackInfo.playerInfo[0].currentPlayerID_OR_attackedPlayerID_OR_one = 1;
        MACRO_CALL_MEMBER(OpenSHC::IO::LowLevelMemory_Func::fillMemory_ByteValue, (&DAT_LowLevelMemory))(
            sizeof(DAT_TileMapState.AIZoneLayer), 0, DAT_TileMapState.AIZoneLayer);
        MACRO_CALL_MEMBER(
            OpenSHC::Map::Navigation::PathFindingState_Func::computeAIZoneLayer, (&DAT_PathFindingState))(1, 2, 1);
        MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::updateWalkLayerAndAIPathCostLayer,
            (&DAT_PathFindingState))(252, 0, 1, 1);
        DAT_GameState.playerDataArray[1].unknownPathBorderDistanceRelated
            = DAT_PathFindingState.distance;
        DAT_TroopValueState.attackInfo.playerInfo[0].currentPlayerID_OR_attackedPlayerID_OR_one = 1;
    }

}
}
