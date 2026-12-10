/**
  HAND WRITTEN - not generated.

  path: 'OpenSHC/Rendering/ViewportRenderState/xyAreValidInline.hpp'

  xyAreValid is an inline function of the original: its body is expanded in place in over a hundred
  functions of the image, while a few others call 0x00401000 out of line. A call through
  MACRO_CALL_MEMBER is never expanded, so the definition lives in this header, and a caller that has
  the body expanded includes it and calls the function directly on the instance:
  DAT_ViewportRenderState::instance.xyAreValid(x, y).
*/

#ifndef OPENSHC_RENDERING_VIEWPORTRENDERSTATE_XYAREVALIDINLINE_HPP
#define OPENSHC_RENDERING_VIEWPORTRENDERSTATE_XYAREVALIDINLINE_HPP

#include "OpenSHC/Map/MapConstants.hpp"
#include "OpenSHC/Rendering/ViewportRenderState.hpp"
#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"

namespace OpenSHC {
namespace Rendering {

    // FUNCTION: STRONGHOLDCRUSADER 0x00401000
    inline OpenSHC::WindowsHelper::Enums::BOOLEnum ViewportRenderState::xyAreValid(uint x, uint y)
    {
        return x <= OpenSHC::Map::MC_MAP_XY_LIMIT_MIN_1 && y <= OpenSHC::Map::MC_MAP_XY_LIMIT_MIN_1
            && this->DAT_BinaryTileMap400x400[y * OpenSHC::Map::MC_MAP_XY_LIMIT + x];
    }

}
}

#endif // OPENSHC_RENDERING_VIEWPORTRENDERSTATE_XYAREVALIDINLINE_HPP
