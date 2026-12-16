#include "../Allies.func.hpp"

#include "OpenSHC/Synchrony/GameSynchronyState.func.hpp"
#include "OpenSHC/Text/TextManager.func.hpp"

#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_TextManagerObject.hpp"

namespace OpenSHC {
namespace UI {
    namespace MenuItems {

        // FUNCTION: STRONGHOLDCRUSADER 0x004AE010
        void Allies::ProcessAllyDeniesRequest(int fromPlayerID, int toPlayerID)
        {
            DAT_GameState.playerDataArray[toPlayerID].goodsRequestTypeByPlayer[fromPlayerID] = 0;
            DAT_GameState.playerDataArray[toPlayerID].goodsRequestAmountByPlayer[fromPlayerID] = 0;
            if (fromPlayerID == DAT_GameSynchronyState.currentPlayerSlotID) {
                strcpy(DAT_GameSynchronyState.receivedChatMessage,
                    MACRO_CALL_MEMBER(Text::TextManager_Func::getTextStringInGroupAtOffset, (&DAT_TextManagerObject))(
                        DE::SHCDE::TEXT_ALLIES2, 0));
                MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::addChatMessageToDisplayList,
                    (&DAT_GameSynchronyState))(fromPlayerID, 0);
            }
        }

    }
}
}
