// disable deprecation warnings for strcpy
#pragma warning(disable : 4996)

#include "../Commands.func.hpp"

#include "OpenSHC/Audio/MSS/SoundSystem.func.hpp"
#include "OpenSHC/IO/ResourceManager.func.hpp"
#include "OpenSHC/Synchrony/GameSynchronyState.func.hpp"
#include "OpenSHC/Text/TextManager.func.hpp"
#include "OpenSHC/Text/UserTextHandler.func.hpp"
#include "OpenSHC/Util/WideCharMultiByteState.func.hpp"
#include "OpenSHC/Audio/mss/SoundFlagsAndLoopCountBitwiseFlagEnum.hpp"
#include "OpenSHC/DE/SHCDE/eTextSections.hpp"
#include "OpenSHC/IO/FileResourceType.hpp"
#include "OpenSHC/Synchrony/GameCommandParameterLocation.hpp"
#include "OpenSHC/Synchrony/GameCommandParameterReadWrite.hpp"
#include "OpenSHC/Synchrony/GameCommandScheduling.hpp"

#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_ProtocolDefinedData.hpp"
#include "OpenSHC/Globals/DAT_ResourceManager.hpp"
#include "OpenSHC/Globals/DAT_SoundSystemState.hpp"
#include "OpenSHC/Globals/DAT_TextManagerObject.hpp"
#include "OpenSHC/Globals/DAT_UserTextHandlerState.hpp"
#include "OpenSHC/Globals/DAT_WideCharMultiByteState.hpp"

namespace OpenSHC {
namespace Synchrony {

    // FUNCTION: STRONGHOLDCRUSADER 0x004895E0
    void Commands::ClickTauntOrChat()
    {
        WCHAR wideMessage[MAX_PATH];
        // the taunt, the message (250 wide characters), the receivers and parameter 0
        DAT_GameSynchronyState.DAT_CommandSize = 544;
        DAT_GameSynchronyState.DAT_GameCommandArray[DAT_GameSynchronyState.DAT_CurrentGameCommandID]
            .time = 0;
        if (DAT_GameSynchronyState.DAT_CommandActionPlan == OpenSHC::Synchrony::GCS_SCHEDULE_AND_SEND) {
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
                (&DAT_GameSynchronyState))(&DAT_GameSynchronyState.DAT_ChatTauntOrMessage,
                sizeof(DAT_GameSynchronyState.DAT_ChatTauntOrMessage),
                OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_SERIALIZE_INTO_PARAM_1);
            MACRO_CALL_MEMBER(OpenSHC::Util::WideCharMultiByteState_Func::multiByteToWideCharWithSize,
                (&DAT_WideCharMultiByteState))(wideMessage,
                MACRO_CALL_MEMBER(OpenSHC::Text::UserTextHandler_Func::getCurrentText, (&DAT_UserTextHandlerState))(),
                250);
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
                (&DAT_GameSynchronyState))(wideMessage, 500, OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS,
                OpenSHC::Synchrony::GCPRW_SERIALIZE_INTO_PARAM_1);
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
                (&DAT_GameSynchronyState))(DAT_GameSynchronyState.DAT_ChatMessageReceiverArray,
                sizeof(DAT_GameSynchronyState.DAT_ChatMessageReceiverArray),
                OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_SERIALIZE_INTO_PARAM_1);
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
                (&DAT_GameSynchronyState))(&DAT_GameSynchronyState.DAT_GameCommandParam0,
                sizeof(DAT_GameSynchronyState.DAT_GameCommandParam0),
                OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_SERIALIZE_INTO_PARAM_1);
            DAT_GameSynchronyState.DAT_CommandActionPlan = OpenSHC::Synchrony::GCS_EXECUTE;
            return;
        }
        if (DAT_GameSynchronyState.DAT_CommandActionPlan != OpenSHC::Synchrony::GCS_EXECUTE) {
            return;
        }
        // only the eight players chat
        if (DAT_GameSynchronyState.protocolInvokerPlayerID < 1
            || DAT_GameSynchronyState.protocolInvokerPlayerID > 8) {
            return;
        }
        int receivers[9] = { 0 };
        int taunt;
        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
            (&DAT_GameSynchronyState))(&taunt, sizeof(taunt), OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS,
            OpenSHC::Synchrony::GCPRW_DESERIALIZE_FROM_PARAM1);
        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
            (&DAT_GameSynchronyState))(wideMessage, 500, OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS,
            OpenSHC::Synchrony::GCPRW_DESERIALIZE_FROM_PARAM1);
        MACRO_CALL_MEMBER(OpenSHC::Util::WideCharMultiByteState_Func::wideCharToMultiByteWithSize,
            (&DAT_WideCharMultiByteState))(DAT_GameSynchronyState.receivedChatMessage, wideMessage, 250);
        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
            (&DAT_GameSynchronyState))(receivers, sizeof(receivers),
            OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_DESERIALIZE_FROM_PARAM1);
        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
            (&DAT_GameSynchronyState))(&DAT_GameSynchronyState.DAT_GameCommandParam0,
            sizeof(DAT_GameSynchronyState.DAT_GameCommandParam0),
            OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_DESERIALIZE_FROM_PARAM1);
        if (receivers[DAT_GameSynchronyState.currentPlayerSlotID] == 0) {
            return;
        }
        // 10000 is a message without a sender
        if (taunt == 10000) {
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::addChatMessageToDisplayList,
                (&DAT_GameSynchronyState))(0, 0);
            return;
        }
        // a negative taunt is an insult for the player in parameter 0: its text replaces the message and its sound
        // is played
        if (taunt < 0) {
            taunt = -1 - taunt;
            strcpy(DAT_GameSynchronyState.receivedChatMessage,
                MACRO_CALL_MEMBER(OpenSHC::Text::TextManager_Func::getTextStringInGroupAtOffset,
                    (&DAT_TextManagerObject))(OpenSHC::DE::SHCDE::TEXT_INSULTS, taunt));
            MACRO_CALL_MEMBER(OpenSHC::IO::ResourceManager_Func::resolveResourceFileName, (&DAT_ResourceManager))(
                OpenSHC::IO::FRT_GFX_SPEECH, DAT_ProtocolDefinedData.insultWavFiles[taunt]);
            MACRO_CALL_MEMBER(OpenSHC::Audio::MSS::SoundSystem_Func::playSoundOnStream3Unk, (&DAT_SoundSystemState))(
                MACRO_CALL_MEMBER(
                    OpenSHC::IO::ResourceManager_Func::getFileNameOfCurrentActiveResource, (&DAT_ResourceManager))(),
                OpenSHC::Audio::MSS::FLAG_SOUND_UNINTERRUPTABLE | OpenSHC::Audio::MSS::FLAG_SOUND_UNKNOWN_FLAG_2
                    | OpenSHC::Audio::MSS::FLAG_SOUND_UNKNOWN_FLAG_1 | 1);
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::addChatMessageToDisplayList,
                (&DAT_GameSynchronyState))(DAT_GameSynchronyState.DAT_GameCommandParam0, 0);
            return;
        }
        // a positive taunt is an insult from the sender; 0 is a typed message
        if (taunt != 0) {
            strcpy(DAT_GameSynchronyState.receivedChatMessage,
                MACRO_CALL_MEMBER(OpenSHC::Text::TextManager_Func::getTextStringInGroupAtOffset,
                    (&DAT_TextManagerObject))(OpenSHC::DE::SHCDE::TEXT_INSULTS, taunt));
            MACRO_CALL_MEMBER(OpenSHC::IO::ResourceManager_Func::resolveResourceFileName, (&DAT_ResourceManager))(
                OpenSHC::IO::FRT_GFX_SPEECH, DAT_ProtocolDefinedData.insultWavFiles[taunt]);
            MACRO_CALL_MEMBER(OpenSHC::Audio::MSS::SoundSystem_Func::playSoundOnStream3Unk, (&DAT_SoundSystemState))(
                MACRO_CALL_MEMBER(
                    OpenSHC::IO::ResourceManager_Func::getFileNameOfCurrentActiveResource, (&DAT_ResourceManager))(),
                OpenSHC::Audio::MSS::FLAG_SOUND_UNINTERRUPTABLE | OpenSHC::Audio::MSS::FLAG_SOUND_UNKNOWN_FLAG_2
                    | OpenSHC::Audio::MSS::FLAG_SOUND_UNKNOWN_FLAG_1 | 1);
        }
        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::addChatMessageToDisplayList,
            (&DAT_GameSynchronyState))(DAT_GameSynchronyState.protocolInvokerPlayerID, 0);
    }

}
}
