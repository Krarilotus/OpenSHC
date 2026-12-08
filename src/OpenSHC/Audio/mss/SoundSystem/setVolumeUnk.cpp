#include "../SoundSystem.func.hpp"

#include "core/Fixes.hpp"
#if OPENSHC_FIXES
#include "OpenSHC/Rendering/Bink/VideoFxVolumeFix.hpp"

#include "OpenSHC/Globals/DAT_BinkControlState.hpp"
#endif

namespace OpenSHC {
namespace Audio {
    namespace MSS {

        // FUNCTION: STRONGHOLDCRUSADER 0x00479E60
        void SoundSystem::setVolumeUnk(int streamIndex, int volume)
        {
            if (!this->waveOutOpenUnk_0x8) {
                return;
            }

            if (streamIndex == -1) {
#if OPENSHC_FIXES
                if (OPENSHC_FIX_ACTIVE(VIDEO_FX_VOLUME)) {
                    // Fix (audio-fixes/video_fx_volume): moving the FX slider leaves a playing video at the volume
                    // it was opened with -> rescale the gain playBINK gave each open video by the new FX volume
                    // (0 while the sound is off).
                    for (int slot = 0; slot < countof(DAT_BinkControlState::instance.binkObjPtrArray); ++slot) {
                        if (DAT_BinkControlState::instance.binkObjPtrArray[slot] != 0) {
                            BinkSetVolume(DAT_BinkControlState::instance.binkObjPtrArray[slot], 0,
                                Rendering::Bink::VideoFxVolumeFix::scaledGain(
                                    Rendering::Bink::VideoFxVolumeFix::openGain[slot],
                                    this->soundActiveUnk_0x0 != 0 ? volume : 0));
                        }
                    }
                }
#endif
                this->sampleVolume = volume;
                for (int i = 1; i < 32; ++i) {
                    AIL_set_sample_volume(
                        this->sample[i], (this->sampleSndStructVolumePercentage_0x3174[i] * volume) / 100);
                }
                return;
            }
            this->streamVolume[streamIndex] = volume;
            if (!this->streamActiveUnk_0x20[streamIndex]) {
                return;
            }
            if (streamIndex == 0) {
                AIL_set_sample_volume(
                    this->musicSampleUnk_0x170, (this->streamFileVolumeCurrentUnk_0x5c[0] * volume) / 100);
                return;
            }
            AIL_set_stream_volume(
                this->stream_0xc[streamIndex], (this->streamFileVolumeCurrentUnk_0x5c[streamIndex] * volume) / 100);
        }

    }
}
}
