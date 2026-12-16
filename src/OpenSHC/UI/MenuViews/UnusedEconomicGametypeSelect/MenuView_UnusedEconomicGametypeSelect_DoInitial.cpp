#include "../UnusedEconomicGametypeSelect.func.hpp"

#include "OpenSHC/UI/Drawing.func.hpp"
#include "OpenSHC/UI/Drawing/PencilRenderCore.func.hpp"
#include "OpenSHC/UI/Drawing/TextureRenderCore.func.hpp"

#include "OpenSHC/Globals/COL_BLACK.hpp"
#include "OpenSHC/Globals/DAT_MenuHandlerState.hpp"
#include "OpenSHC/Globals/DAT_PencilRenderCore.hpp"
#include "OpenSHC/Globals/DAT_TextureRenderCoreObject.hpp"
#include "OpenSHC/Globals/DAT_WindowAndDirectDraw.hpp"
#include "OpenSHC/Globals/INT_00b95f68.hpp"

namespace OpenSHC {
namespace UI {
    namespace MenuViews {

        // FUNCTION: STRONGHOLDCRUSADER 0x00425A40
        void UnusedEconomicGametypeSelect::MenuView_UnusedEconomicGametypeSelect_DoInitial()
        {
            MACRO_CALL_MEMBER(UI::Drawing::PencilRenderCore_Func::drawColorBox, (&DAT_PencilRenderCore))(0, 0,
                DAT_WindowAndDirectDraw.resolutionX, DAT_WindowAndDirectDraw.resolutionY,
                COL_BLACK.shortValue);
            MACRO_CALL(UI::Drawing_Func::DrawOuterMenuBorder)();
            MACRO_CALL_MEMBER(
                UI::Drawing::TextureRenderCore_Func::drawGfxOnFlaggedSurface, (&DAT_TextureRenderCoreObject))(0,
                (DAT_WindowAndDirectDraw.resolutionX
                    - DAT_TextureRenderCoreObject.loadedGfxArray[0].width)
                    / 2,
                (DAT_WindowAndDirectDraw.resolutionY
                    - DAT_TextureRenderCoreObject.loadedGfxArray[0].height)
                    / 2);
            int const borderHeight = DAT_WindowAndDirectDraw.mainMenuBorderHeight;
            int const borderWidth = DAT_WindowAndDirectDraw.mainMenuBorderWidth;
            Menu* const menu = DAT_MenuHandlerState.currentMenu;
            menu->xPosition = borderWidth;
            menu->yPosition = borderHeight;
            DAT_MenuHandlerState.x = borderWidth;
            DAT_MenuHandlerState.y = borderHeight;
            INT_00b95f68 = FALSE;
        }

    }
}
}
