// State shared by the two halves of the VIDEO_FX_VOLUME fix (audio-fixes/video_fx_volume): playBINK opens a video
// with the FX volume applied, and SoundSystem::setVolumeUnk applies a moved FX slider to the videos playing.
// Hand-written, not generated. Defines nothing unless the build compiles the fixes.

#pragma once

#include "core/Fixes.hpp"

#if OPENSHC_FIXES

namespace OpenSHC {
namespace Rendering {
    namespace Bink {
        namespace VideoFxVolumeFix {

            // Per video slot (BinkControlClass::binkObjPtrArray), the gain playBINK gave the video before the FX
            // volume is applied: the file's sound volume * 250, or 0 when it was opened with the sound off.
            __declspec(selectany) int openGain[2] = { 0, 0 };

            // gain scaled by an FX volume, the volume clamped to 0..100 first
            inline int scaledGain(int gain, int fxVolume)
            {
                if (fxVolume < 0) {
                    fxVolume = 0;
                } else if (fxVolume > 100) {
                    fxVolume = 100;
                }
                return gain * fxVolume / 100;
            }

        }
    }
}
}

#endif
