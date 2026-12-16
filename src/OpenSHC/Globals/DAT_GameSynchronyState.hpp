/**
  THIS FILE IS AUTO GENERATED
  Communicate changes to the dev team (e.g. via a Pull Request).
  Changes get lost otherwise.

  path: 'OpenSHC/Globals/DAT_GameSynchronyState.hpp'
*/

#pragma once

#include "OpenSHC/Synchrony/GameSynchronyState.hpp"

// GLOBAL: STRONGHOLDCRUSADER 0x0191D768
// OpenSHC::DAT_GameSynchronyState

namespace OpenSHC {

using OpenSHC::Synchrony::GameSynchronyState;

extern GameSynchronyState DAT_GameSynchronyState;
// The resolver's `ptr`, kept as a constant pointer: it compiles differently from `(&DAT_GameSynchronyState)->`.
extern __declspec(selectany) GameSynchronyState* const DAT_GameSynchronyState_ptr = &DAT_GameSynchronyState;
} // namespace OpenSHC
