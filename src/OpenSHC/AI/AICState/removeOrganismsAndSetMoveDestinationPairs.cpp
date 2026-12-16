#include "../AICState.func.hpp"

#include "OpenSHC/Map/LandscapeState.func.hpp"
#include "OpenSHC/Map/Navigation/PathFindingState.func.hpp"
#include "OpenSHC/AI/AIType.hpp"
#include "OpenSHC/AI/AITypeInt.hpp"
#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"

#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_LandscapeState.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_TroopValueState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

namespace OpenSHC {
namespace AI {

    // FUNCTION: STRONGHOLDCRUSADER 0x004CE430
    void AICState::removeOrganismsAndSetMoveDestinationPairs(int playerID)
    {
        // Clear a tree standing on the target tile
        int const organismID
            = DAT_TileMapState.OrganismLayer
                  [DAT_ViewportRenderState
                          .translationMatrix[DAT_GameState.playerDataArray[playerID].shortestDistanceY]
                          .addXgetTile
                      + DAT_GameState.playerDataArray[playerID].shortestDistanceX];
        if (organismID != 0) {
            MACRO_CALL_MEMBER(OpenSHC::Map::LandscapeState_Func::removeTree, (&DAT_LandscapeState))(organismID);
        }

        // Hardcoded exception: the Sultan keeps a smaller distance than all other AIs
        int const aicIndex = DAT_GameState.playerDataArray[playerID].aiType - 1;
        int extraDistance;
        if (aicIndex == OpenSHC::AI::AIT_SULTAN - 1) {
            extraDistance = 8;
        } else {
            extraDistance = 20;
        }
        MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::findLinkageBasedPathOrWalkRadius,
            (&DAT_PathFindingState))(DAT_GameState.playerDataArray[playerID].shortestDistanceX,
            DAT_GameState.playerDataArray[playerID].shortestDistanceY, -1, -1, 10000, FALSE);
        MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::setMoveDestinationPairs,
            (&DAT_PathFindingState))(playerID - 1, DAT_GameState.playerDataArray[playerID].attackedPlayerID,
            DAT_TroopValueState.attackInfo.playerInfo[playerID - 1].someMinimumDistance + extraDistance);
    }

}
}
