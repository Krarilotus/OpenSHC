#include "../Credits.func.hpp"

#include "OpenSHC/Audio/MSS/SoundSystem.func.hpp"
#include "OpenSHC/Rendering/Bink/BinkControlClass.func.hpp"

#include "OpenSHC/Globals/DAT_00ed2bd8.hpp"
#include "OpenSHC/Globals/DAT_ARRAY_00eb9b68.hpp"
#include "OpenSHC/Globals/DAT_ARRAY_00ec0348.hpp"
#include "OpenSHC/Globals/DAT_BinkControlState.hpp"
#include "OpenSHC/Globals/DAT_SoundSystemState.hpp"
#include "OpenSHC/Globals/DAT_UnknownBinkCount.hpp"
#include "OpenSHC/Globals/DAT_UnknownBinkIndex.hpp"
#include "OpenSHC/Globals/DWORD_00eb9ac4.hpp"
#include "OpenSHC/Globals/INT_00eb1230.hpp"
#include "OpenSHC/Globals/INT_00eb9ac0.hpp"
#include "OpenSHC/Globals/INT_00ed27a4.hpp"

namespace OpenSHC {
namespace UI {
    namespace Credits {

        using OpenSHC::DE::SHCDE::eMusicIDs;

        // FUNCTION: STRONGHOLDCRUSADER 0x004DA200
        void EndCreditsSegmentAndAdvanceToNext()
        {
            MACRO_CALL_MEMBER(OpenSHC::Audio::MSS::SoundSystem_Func::endSoundStream, (&DAT_SoundSystemState))(
                OpenSHC::Audio::MSS::enums::SND_STR_SFX_1Unk);
            DAT_SoundSystemState.streamFlagsUnkAndLoopCount_0x34[4] = 0;
            DAT_SoundSystemState.streamFlagsUnkAndLoopCount_0x34[3] = 0;
            MACRO_CALL_MEMBER(OpenSHC::Audio::MSS::SoundSystem_Func::endSoundStream, (&DAT_SoundSystemState))(
                OpenSHC::Audio::MSS::enums::SND_STR_SPEECH_1);
            MACRO_CALL_MEMBER(OpenSHC::Audio::MSS::SoundSystem_Func::endSoundStream, (&DAT_SoundSystemState))(
                OpenSHC::Audio::MSS::enums::SND_STR_SPEECH_2);
            if (INT_00ed27a4 != 2) {
                MACRO_CALL_MEMBER(
                    OpenSHC::Rendering::Bink::BinkControlClass_Func::stopBinkPlayback, (&DAT_BinkControlState))(0);
                MACRO_CALL_MEMBER(
                    OpenSHC::Rendering::Bink::BinkControlClass_Func::stopBinkPlayback, (&DAT_BinkControlState))(1);
            }
            DWORD_00eb9ac4 = 0;
            INT_00eb1230 = 0;
            INT_00eb9ac0 = 0;
            DAT_00ed2bd8 = 0;
            for (int i = 0; i < 24; i++) {
                DAT_ARRAY_00ec0348[i].type = 0;
            }
            for (DAT_UnknownBinkIndex += 1; DAT_UnknownBinkIndex < DAT_UnknownBinkCount;
                DAT_UnknownBinkIndex += 1) {
                if (DAT_ARRAY_00eb9b68[DAT_UnknownBinkIndex].commandType == 39) {
                    MACRO_CALL_MEMBER(
                        OpenSHC::Audio::MSS::SoundSystem_Func::setSomeSoundTime, (&DAT_SoundSystemState))();
                    MACRO_CALL_MEMBER(
                        OpenSHC::Audio::MSS::SoundSystem_Func::setupVolumeAndSoundID, (&DAT_SoundSystemState))(
                        (eMusicIDs)DAT_ARRAY_00eb9b68[DAT_UnknownBinkIndex].soundStream);
                }
                if (DAT_ARRAY_00eb9b68[DAT_UnknownBinkIndex].commandType == 31) {
                    break;
                }
            }
        }

    }
}
}
