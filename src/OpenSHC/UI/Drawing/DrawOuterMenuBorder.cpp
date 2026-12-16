#include "../Drawing.func.hpp"

#include "OpenSHC/UI/Drawing/TextureRenderCore.func.hpp"

#include "OpenSHC/Globals/DAT_TextureRenderCoreObject.hpp"
#include "OpenSHC/Globals/DAT_WindowAndDirectDraw.hpp"

namespace OpenSHC {
namespace UI {

    // FUNCTION: STRONGHOLDCRUSADER 0x00424BE0
    void Drawing::DrawOuterMenuBorder()
    {
        if (DAT_WindowAndDirectDraw.resolutionX <= 1024
            && DAT_WindowAndDirectDraw.resolutionY <= 768) {
            return;
        }
        MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::drawGfxOnFlaggedSurface,
            (&DAT_TextureRenderCoreObject))(DAT_TextureRenderCoreObject.totalLoadedGfx - 1,
            (DAT_WindowAndDirectDraw.resolutionX
                - DAT_TextureRenderCoreObject
                    .loadedGfxArray[DAT_TextureRenderCoreObject.totalLoadedGfx - 1]
                    .width)
                / 2,
            (DAT_WindowAndDirectDraw.resolutionY
                - DAT_TextureRenderCoreObject
                    .loadedGfxArray[DAT_TextureRenderCoreObject.totalLoadedGfx - 1]
                    .height)
                / 2);
    }

}
}
