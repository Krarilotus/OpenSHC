/**
  THIS FILE IS AUTO GENERATED
  Communicate changes to the dev team (e.g. via a Pull Request).
  Changes get lost otherwise.

  path: 'OpenSHC/Globals/DAT_SoundSystemState.hpp'
*/

#pragma once

#include "OpenSHC/Audio/MSS/SoundSystem.hpp"

// GLOBAL: STRONGHOLDCRUSADER 0x01127DD0
// OpenSHC::DAT_SoundSystemState

namespace OpenSHC {

using OpenSHC::Audio::MSS::SoundSystem;

extern SoundSystem DAT_SoundSystemState;
// The resolver's `ptr`, kept as a constant pointer: it compiles differently from `(&DAT_SoundSystemState)->`.
extern __declspec(selectany) SoundSystem* const DAT_SoundSystemState_ptr = &DAT_SoundSystemState;
} // namespace OpenSHC
