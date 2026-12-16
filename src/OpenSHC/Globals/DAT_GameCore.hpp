/**
  THIS FILE IS AUTO GENERATED
  Communicate changes to the dev team (e.g. via a Pull Request).
  Changes get lost otherwise.

  path: 'OpenSHC/Globals/DAT_GameCore.hpp'
*/

#pragma once

#include "OpenSHC/Game/GameCore.hpp"

// GLOBAL: STRONGHOLDCRUSADER 0x01FE7D10
// OpenSHC::DAT_GameCore

namespace OpenSHC {

using OpenSHC::Game::GameCore;

extern GameCore DAT_GameCore;
// The resolver's `ptr`, kept as a constant pointer: it compiles differently from `(&DAT_GameCore)->`.
extern __declspec(selectany) GameCore* const DAT_GameCore_ptr = &DAT_GameCore;
} // namespace OpenSHC
