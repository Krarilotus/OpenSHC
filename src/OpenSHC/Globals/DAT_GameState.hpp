/**
  THIS FILE IS AUTO GENERATED
  Communicate changes to the dev team (e.g. via a Pull Request).
  Changes get lost otherwise.

  path: 'OpenSHC/Globals/DAT_GameState.hpp'
*/

#pragma once

#include "OpenSHC/Game/GameStateStructures.hpp"

// GLOBAL: STRONGHOLDCRUSADER 0x0112B0B8
// OpenSHC::DAT_GameState

namespace OpenSHC {

using OpenSHC::Game::GameStateStructures;

extern GameStateStructures DAT_GameState;
// The resolver's `ptr`, kept as a constant pointer: it compiles differently from `(&DAT_GameState)->`.
extern __declspec(selectany) GameStateStructures* const DAT_GameState_ptr = &DAT_GameState;
} // namespace OpenSHC
