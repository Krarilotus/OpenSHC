#include "../Drawing.func.hpp"

#include "OpenSHC/UI/Drawing/TextureRenderCore.func.hpp"

#include "OpenSHC/Globals/DAT_TextureRenderCoreObject.hpp"
#include "OpenSHC/Globals/DAT_WindowAndDirectDraw.hpp"

namespace OpenSHC {
namespace UI {

    // FUNCTION: STRONGHOLDCRUSADER 0x004DA640
    void Drawing::RenderMenuGfxHelper(int gfxIndex, int x, int y, int blendStrength)
    {
        MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::renderGfxTgxWithBlending,
            (&DAT_TextureRenderCoreObject))(gfxIndex, DAT_WindowAndDirectDraw.mainMenuBorderWidth + x,
            DAT_WindowAndDirectDraw.mainMenuBorderHeight + y, blendStrength);
    }

}
}
