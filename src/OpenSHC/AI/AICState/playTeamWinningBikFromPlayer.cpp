#include "../AICState.func.hpp"

#include "OpenSHC/Map/Units/UnitsState.func.hpp"
#include "OpenSHC/Rendering/Bink/AIMessageQueue.func.hpp"

#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/DAT_VideoBikQueue.hpp"

namespace OpenSHC {
namespace AI {

    // FUNCTION: STRONGHOLDCRUSADER 0x004D1000
    void AICState::playTeamWinningBikFromPlayer(int playerID)
    {
        if (MACRO_CALL_MEMBER(Map::Units::UnitsState_Func::getAliveLordForPlayer, (&DAT_UnitsState))(playerID) == 0) {
            return;
        }
        if (DAT_GameState.playerDataArray[playerID].aiBuildingDestroyChoiceTracker != 0) {
            return;
        }
        if (DAT_GameState.playerDataArray[playerID].aiNervousActionsTracker != 0) {
            return;
        }

        MACRO_CALL_MEMBER(Rendering::Bink::AIMessageQueue_Func::playBikVideoFromPlayer, (&DAT_VideoBikQueue))(
            playerID, DAT_GameState.playerDataArray[playerID].aiType - 1, 30);
    }
}
}
