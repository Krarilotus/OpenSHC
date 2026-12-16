/**
  THIS FILE IS AUTO GENERATED
  Communicate changes to the dev team (e.g. via a Pull Request).
  Changes get lost otherwise.

  path: 'OpenSHC/Globals/DAT_WindowAndDirectDraw.hpp'
*/

#pragma once

#include "OpenSHC/UI/Drawing/WindowAndDirectDraw.hpp"

// GLOBAL: STRONGHOLDCRUSADER 0x00F98338
// OpenSHC::DAT_WindowAndDirectDraw

namespace OpenSHC {

using OpenSHC::UI::Drawing::WindowAndDirectDraw;

extern WindowAndDirectDraw DAT_WindowAndDirectDraw;
// The resolver's `ptr`, kept as a constant pointer: it compiles differently from `(&DAT_WindowAndDirectDraw)->`.
extern __declspec(selectany) WindowAndDirectDraw* const DAT_WindowAndDirectDraw_ptr = &DAT_WindowAndDirectDraw;
} // namespace OpenSHC
