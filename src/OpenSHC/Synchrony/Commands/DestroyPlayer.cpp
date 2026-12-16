// disable deprecation warnings for strcpy
#pragma warning(disable : 4996)

#include "../Commands.func.hpp"

#include "OpenSHC/Game/GameStateStructures.func.hpp"
#include "OpenSHC/Synchrony/GameSynchronyState.func.hpp"
#include "OpenSHC/Text/TextManager.func.hpp"
#include "OpenSHC/DE/SHCDE/eTextSections.hpp"
#include "OpenSHC/Synchrony/GameCommandParameterLocation.hpp"
#include "OpenSHC/Synchrony/GameCommandParameterReadWrite.hpp"
#include "OpenSHC/Synchrony/GameCommandScheduling.hpp"

#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_TextManagerObject.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"

namespace OpenSHC {
namespace Synchrony {

    // FUNCTION: STRONGHOLDCRUSADER 0x0048A8A0
    void Commands::DestroyPlayer()
    {
        // the player's slot and the number of the connection text
        DAT_GameSynchronyState.DAT_CommandSize = 4;
        if (DAT_GameSynchronyState.DAT_CommandActionPlan == OpenSHC::Synchrony::GCS_SCHEDULE_AND_SEND) {
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
                (&DAT_GameSynchronyState))(&DAT_GameSynchronyState.DAT_GameCommandParam0, 2,
                OpenSHC::Synchrony::GCPL_DYNAMIC_COMMAND_DATA_ADDRESS,
                OpenSHC::Synchrony::GCPRW_SERIALIZE_INTO_PARAM_1);
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
                (&DAT_GameSynchronyState))(&DAT_GameSynchronyState.DAT_GameCommandParam1, 2,
                OpenSHC::Synchrony::GCPL_DYNAMIC_COMMAND_DATA_ADDRESS,
                OpenSHC::Synchrony::GCPRW_SERIALIZE_INTO_PARAM_1);
            return;
        }
        if (DAT_GameSynchronyState.DAT_CommandActionPlan != OpenSHC::Synchrony::GCS_EXECUTE) {
            return;
        }
        short readBuffer;
        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
            (&DAT_GameSynchronyState))(&readBuffer, 2, OpenSHC::Synchrony::GCPL_DYNAMIC_COMMAND_DATA_ADDRESS,
            OpenSHC::Synchrony::GCPRW_DESERIALIZE_FROM_PARAM1);
        DAT_GameSynchronyState.DAT_GameCommandParam0 = readBuffer;
        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
            (&DAT_GameSynchronyState))(&readBuffer, 2, OpenSHC::Synchrony::GCPL_DYNAMIC_COMMAND_DATA_ADDRESS,
            OpenSHC::Synchrony::GCPRW_DESERIALIZE_FROM_PARAM1);
        DAT_GameSynchronyState.DAT_GameCommandParam1 = readBuffer;
        DAT_GameSynchronyState.unknownIncrementBy40_01 -= 40;
        if (DAT_GameSynchronyState
                    .currentPlayerFullIDArray[DAT_GameSynchronyState.DAT_GameCommandParam0]
                != -1
            && DAT_GameSynchronyState.DAT_GameCommandParam0
                != DAT_GameSynchronyState.currentPlayerSlotID) {
            // another player leaves: out of the session, out of the game and out of the lobby's lists
            if (DAT_GameSynchronyState.DPLAYX_4A != NULL) {
                DAT_GameSynchronyState.DPLAYX_4A->DestroyPlayer(DAT_GameSynchronyState
                        .currentPlayerFullIDArray[DAT_GameSynchronyState.DAT_GameCommandParam0]);
            }
            MACRO_CALL_MEMBER(OpenSHC::Game::GameStateStructures_Func::destroyPlayerCompletely, (&DAT_GameState))(
                DAT_GameSynchronyState.DAT_GameCommandParam0);
            int const playerID = DAT_GameSynchronyState.DAT_GameCommandParam0;
            int const lordID = DAT_GameState.playerDataArray[playerID].lordID;
            if (DAT_UnitsState.units[lordID].uid
                == DAT_GameState.playerDataArray[playerID].lordUID) {
                DAT_UnitsState.units[lordID].lastEncounteredEnemyPlayerID = 0;
            }
            // these two read the slot from the parameter, the three after them from the local (the local or the
            // parameter in all five loses the match)
            DAT_GameSynchronyState
                .currentPlayerFullIDArray[DAT_GameSynchronyState.DAT_GameCommandParam0] = -1;
            DAT_GameSynchronyState
                .DAT_PlayerSlotArraySomeValue[DAT_GameSynchronyState.DAT_GameCommandParam0] = 0;
            DAT_GameSynchronyState.isIncludedPlayer[playerID] = FALSE;
            DAT_GameSynchronyState.DAT_PlayerGroupArray[playerID] = 0;
            DAT_GameSynchronyState.DAT_MultiplayerGameVersions[playerID] = 0;
            // "has left the game"
            strcpy(DAT_GameSynchronyState.receivedChatMessage,
                MACRO_CALL_MEMBER(OpenSHC::Text::TextManager_Func::getTextStringInGroupAtOffset,
                    (&DAT_TextManagerObject))(OpenSHC::DE::SHCDE::TEXT_XPLAY_WAITING_ROOM, 89));
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::addChatMessageToDisplayList,
                (&DAT_GameSynchronyState))(DAT_GameSynchronyState.DAT_GameCommandParam0, 0);
            DAT_GameSynchronyState.DAT_PlayerNames[DAT_GameSynchronyState.DAT_GameCommandParam0][0]
                = '\0';
            return;
        }
        if (DAT_GameSynchronyState.DAT_GameCommandParam0
                == DAT_GameSynchronyState.currentPlayerSlotID
            && !DAT_GameSynchronyState.connectionNoticeShown) {
            // this machine is the one removed: it shows the connection text once
            DAT_GameSynchronyState.connectionNoticeShown = 1;
            strcpy(DAT_GameSynchronyState.receivedChatMessage,
                MACRO_CALL_MEMBER(OpenSHC::Text::TextManager_Func::getTextStringInGroupAtOffset,
                    (&DAT_TextManagerObject))(OpenSHC::DE::SHCDE::TEXT_MULTIPLAYER_CONNECTION,
                    DAT_GameSynchronyState.DAT_GameCommandParam1));
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::addChatMessageToDisplayList,
                (&DAT_GameSynchronyState))(DAT_GameSynchronyState.currentPlayerSlotID, 0);
        }
    }

}
}
