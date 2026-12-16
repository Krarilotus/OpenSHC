/**
  THIS FILE IS AUTO GENERATED
  Communicate changes to the dev team (e.g. via a Pull Request).
  Changes get lost otherwise.

  path: 'OpenSHC/Globals/SEC_RNG.hpp'
*/

#pragma once

#include "OpenSHC/Random/RNG.hpp"

// GLOBAL: STRONGHOLDCRUSADER 0x01A279C0
// OpenSHC::SEC_RNG

namespace OpenSHC {

using OpenSHC::Random::RNG;

extern RNG SEC_RNG;
// The resolver's `ptr`, kept as a constant pointer: it compiles differently from `(&SEC_RNG)->`.
extern __declspec(selectany) RNG* const SEC_RNG_ptr = &SEC_RNG;
} // namespace OpenSHC
