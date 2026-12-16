#include "../General.func.hpp"

#include "OpenSHC/UI/Drawing/TextureRenderCore.func.hpp"

#include "OpenSHC/Globals/DAT_TextureRenderCoreObject.hpp"
#include "OpenSHC/Globals/DAT_WindowAndDirectDraw.hpp"

namespace OpenSHC {
namespace UI {
    namespace MenuViews {
        namespace General {

            // FUNCTION: STRONGHOLDCRUSADER 0x004271E0
            void MenuView_General_DoEveryFrame_FirstGfxCentered()
            {
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::drawGfxOnFlaggedSurface,
                    (&DAT_TextureRenderCoreObject))(0,
                    (DAT_WindowAndDirectDraw.resolutionX
                        - DAT_TextureRenderCoreObject.loadedGfxArray[0].width)
                        / 2,
                    (DAT_WindowAndDirectDraw.resolutionY
                        - DAT_TextureRenderCoreObject.loadedGfxArray[0].height)
                        / 2);
            }

        }
    }
}
}
