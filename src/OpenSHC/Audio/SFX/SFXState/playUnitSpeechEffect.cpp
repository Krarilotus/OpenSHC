// disable deprecation warnings for strcpy
#pragma warning(disable : 4996)

#include "../SFXState.func.hpp"

#include "OpenSHC/Audio/mss/SoundSystem.func.hpp"
#include "OpenSHC/OS.func.hpp"
#include "OpenSHC/string-literals.hpp"

#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_LastSpeechSFXFilename.hpp"
#include "OpenSHC/Globals/DAT_SoundSystemState.hpp"
#include "OpenSHC/Globals/DAT_SpeechDefinedData.hpp"

#include "core/Fixes.hpp"

namespace OpenSHC {
namespace Audio {
    namespace SFX {

#if OPENSHC_FIXES
        // ucp2-legacy/o_restore_arabian_engineer_speech: selectedLordTypeUnk of the Arabian lord
        static int const ARABIAN_LORD_TYPE = 1;
#endif

        // TODO: Confirm: Seems to be for engineers speech, triggers on them and has switch for second campaign

        // FUNCTION: STRONGHOLDCRUSADER 0x0044A290
        void SFXState::playUnitSpeechEffect(uint speechEffectID)
        {
            int soundVariantIndex = 0;
            if (speechEffectID > 39) {
                return;
            }

            int soundVariantCount = DAT_SpeechDefinedData::instance.SpeechEffectPathArray[speechEffectID].field_0x0;
            if (!soundVariantCount) {
                return;
            }
            if (1 < soundVariantCount) {
                soundVariantIndex = DAT_SpeechDefinedData::instance.SpeechEffectPathArray[speechEffectID].field_0xc++;
                if (DAT_SpeechDefinedData::instance.SpeechEffectPathArray[speechEffectID].field_0xc
                    >= soundVariantCount) {
                    DAT_SpeechDefinedData::instance.SpeechEffectPathArray[speechEffectID].field_0xc = 0;
                }
            }

            char fullSoundPath[64];
#if OPENSHC_FIXES
            // Fix (ucp2-legacy/o_restore_arabian_engineer_speech): the Arabian lines of the siege engines are only
            // used in the second historic campaign -> use them whenever the player's lord is the Arabian one,
            // and the European lines otherwise.
            bool const useArabianSound = OPENSHC_FIX_ACTIVE(ARABIAN_ENGINEER_SPEECH)
                ? DAT_GameCore::instance.selectedLordTypeUnk == ARABIAN_LORD_TYPE
                : DAT_GameCore::instance.historicCampaignNumber == 2;
            if (useArabianSound) {
#else
            if (DAT_GameCore::instance.historicCampaignNumber == 2) {
#endif
                MACRO_CALL(OS_Func::_sprintf)(fullSoundPath, s_fx_speech_s_005a4d68,
                    DAT_SpeechDefinedData::instance.SpeechEffectPathArray[soundVariantIndex + speechEffectID]
                        .arabianSound);
            } else {
                MACRO_CALL(OS_Func::_sprintf)(fullSoundPath, s_fx_speech_s_005a4d68,
                    DAT_SpeechDefinedData::instance.SpeechEffectPathArray[soundVariantIndex + speechEffectID]
                        .europeanSound);
            }

            if (!MACRO_CALL(OS_Func::__stricmp)(fullSoundPath, DAT_LastSpeechSFXFilename::instance)) {
                if (MACRO_CALL_MEMBER(MSS::SoundSystem_Func::isSampleOrStreamPlaying, DAT_SoundSystemState::ptr)(
                        MSS::enums::SND_STR_SPEECH_1)
                    || MACRO_CALL_MEMBER(MSS::SoundSystem_Func::isSampleOrStreamPlaying, DAT_SoundSystemState::ptr)(
                        MSS::enums::SND_STR_SPEECH_2)) {
                    return;
                }
            }
            strcpy(DAT_LastSpeechSFXFilename::instance, fullSoundPath);
            MACRO_CALL_MEMBER(MSS::SoundSystem_Func::playSoundOnSpeechStream, DAT_SoundSystemState::ptr)(fullSoundPath);
        }

    }
}
}
