#include "../ViewportRenderState.func.hpp"

// xyAreValid (0x00401000) is defined inline in this header, so that the functions which have its body expanded
// can include it. This file keeps the resolver's reference to it, which emits the out-of-line copy.
#include "xyAreValidInline.hpp"
