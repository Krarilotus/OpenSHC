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

    // FUNCTION: STRONGHOLDCRUSADER 0x0048B4E0
    void Commands::VoteKick_SEND_L_E_C_A_F_H_ZAP()
    {
        DAT_GameSynchronyState.DAT_CommandSize = 4;
        DAT_GameSynchronyState.DAT_GameCommandArray[DAT_GameSynchronyState.DAT_CurrentGameCommandID]
            .time = 0;
        if (DAT_GameSynchronyState.DAT_CommandActionPlan == OpenSHC::Synchrony::GCS_SCHEDULE_AND_SEND) {
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
                (&DAT_GameSynchronyState))(&DAT_GameSynchronyState.DAT_GameCommandParam0, 2,
                OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_SERIALIZE_INTO_PARAM_1);
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
                (&DAT_GameSynchronyState))(&DAT_GameSynchronyState.DAT_GameCommandParam1, 2,
                OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_SERIALIZE_INTO_PARAM_1);
            DAT_GameSynchronyState.DAT_CommandActionPlan = OpenSHC::Synchrony::GCS_EXECUTE;
            return;
        }
        if (DAT_GameSynchronyState.DAT_CommandActionPlan != OpenSHC::Synchrony::GCS_EXECUTE) {
            return;
        }
        short readBuffer;
        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
            (&DAT_GameSynchronyState))(&readBuffer, 2, OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS,
            OpenSHC::Synchrony::GCPRW_DESERIALIZE_FROM_PARAM1);
        DAT_GameSynchronyState.DAT_GameCommandParam0 = readBuffer;
        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
            (&DAT_GameSynchronyState))(&readBuffer, 2, OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS,
            OpenSHC::Synchrony::GCPRW_DESERIALIZE_FROM_PARAM1);
        DAT_GameSynchronyState.DAT_GameCommandParam1 = readBuffer;
        if ((DAT_GameSynchronyState.DAT_GameCommandParam0
                == DAT_GameSynchronyState.currentPlayerSlotID)
            && (DAT_GameSynchronyState.connectionNoticeShown == 0)) {
            DAT_GameSynchronyState.connectionNoticeShown = 0;
            strcpy(DAT_GameSynchronyState.receivedChatMessage,
                MACRO_CALL_MEMBER(OpenSHC::Text::TextManager_Func::getTextStringInGroupAtOffset,
                    (&DAT_TextManagerObject))(OpenSHC::DE::SHCDE::TEXT_MULTIPLAYER_CONNECTION,
                    DAT_GameSynchronyState.DAT_GameCommandParam1));
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::addChatMessageToDisplayList,
                (&DAT_GameSynchronyState))(DAT_GameSynchronyState.currentPlayerSlotID, 0);
        }
        if (DAT_GameSynchronyState
                .currentPlayerFullIDArray[DAT_GameSynchronyState.DAT_GameCommandParam0]
            != -1) {
            if (DAT_GameSynchronyState.DPLAYX_4A != NULL) {
                DAT_GameSynchronyState.DPLAYX_4A->DestroyPlayer(DAT_GameSynchronyState
                        .currentPlayerFullIDArray[DAT_GameSynchronyState.DAT_GameCommandParam0]);
            }
            MACRO_CALL_MEMBER(OpenSHC::Game::GameStateStructures_Func::destroyPlayerCompletely, (&DAT_GameState))(
                DAT_GameSynchronyState.DAT_GameCommandParam0);
            int const playerID = DAT_GameSynchronyState.DAT_GameCommandParam0;
            int const lordID
                = DAT_GameState.playerDataArray[DAT_GameSynchronyState.DAT_GameCommandParam0]
                      .lordID;
            if (DAT_UnitsState.units[lordID].uid
                == DAT_GameState.playerDataArray[DAT_GameSynchronyState.DAT_GameCommandParam0]
                    .lordUID) {
                DAT_UnitsState.units[lordID].lastEncounteredEnemyPlayerID = 0;
            }
            DAT_GameSynchronyState.currentPlayerFullIDArray[playerID] = -1;
            DAT_GameSynchronyState
                .DAT_PlayerSlotArraySomeValue[DAT_GameSynchronyState.DAT_GameCommandParam0] = 0;
            // "has left the game"
            strcpy(DAT_GameSynchronyState.receivedChatMessage,
                MACRO_CALL_MEMBER(OpenSHC::Text::TextManager_Func::getTextStringInGroupAtOffset,
                    (&DAT_TextManagerObject))(OpenSHC::DE::SHCDE::TEXT_XPLAY_WAITING_ROOM, 89));
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::addChatMessageToDisplayList,
                (&DAT_GameSynchronyState))(DAT_GameSynchronyState.DAT_GameCommandParam0, 0);
            DAT_GameSynchronyState.DAT_PlayerNames[DAT_GameSynchronyState.DAT_GameCommandParam0][0]
                = '\0';
            DAT_GameSynchronyState
                .receivedSyncStatusByPlayerUnk[DAT_GameSynchronyState.DAT_GameCommandParam0] = 2;
            DAT_GameSynchronyState
                .syncRelatedStatusArray[DAT_GameSynchronyState.DAT_GameCommandParam0] = 1;
        }
    }

}
}
