#include "../ChooseNetworkServiceProvider.func.hpp"

#include "OpenSHC/Text/TextManager.func.hpp"
#include "OpenSHC/UI/Drawing/PencilRenderCore.func.hpp"
#include "OpenSHC/DE/SHCDE/eTextSections.hpp"
#include "OpenSHC/Rendering/Colors/ColorsEnum.hpp"
#include "OpenSHC/Text/TextAlignment.hpp"
#include "OpenSHC/UI/Enums/BuildingsAndStatusMenuTabType.hpp"

#include "OpenSHC/Globals/COL_VERY_SOFT_YELLOW.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_PencilRenderCore.hpp"
#include "OpenSHC/Globals/DAT_TextManagerObject.hpp"

namespace OpenSHC {
namespace UI {
    namespace MenuModals {

        // FUNCTION: STRONGHOLDCRUSADER 0x0047C860
        void ChooseNetworkServiceProvider::MenuModalRenderFunction_ChooseNetworkServiceProvider(
            int x, int y, int width, int height)
        {
            // "Service Providers"
            MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawHeaderTextBanner,
                (&DAT_PencilRenderCore))(OpenSHC::DE::SHCDE::TEXT_MULTIPLAYER_CONNECTION, 6, x, y, width, height);
            if (DAT_GameSynchronyState.kickedAtTime != 0) {
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawBlendedBlackBox,
                    (&DAT_PencilRenderCore))(x, y - 60, x + width, y - 18, 16);
                // "You Were Ejected!"
                MACRO_CALL_MEMBER(OpenSHC::Text::TextManager_Func::renderTextToScreen, (&DAT_TextManagerObject))(
                    MACRO_CALL_MEMBER(OpenSHC::Text::TextManager_Func::getTextStringInGroupAtOffset,
                        (&DAT_TextManagerObject))(OpenSHC::DE::SHCDE::TEXT_XPLAY_WAITING_ROOM, 92),
                    width / 2 + x, y - 50, OpenSHC::Text::TTA_CENTER, OpenSHC::Rendering::Colors::COL_CCFAFF, 16, FALSE,
                    0);
                if (timeGetTime() - DAT_GameSynchronyState.kickedAtTime > 5000) {
                    DAT_GameSynchronyState.kickedAtTime = 0;
                }
            }
            // the list: a dimmed box, its outline and the scroll bar's column, every coordinate from the four edges in
            // a block of their own: with only the top, the bottom and left - 1 as locals, x and y swap registers
            {
                int const left = x + 40;
                int const top = y + 85;
                int const right = x + 460;
                int const bottom = y + 165;
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::dimBox, (&DAT_PencilRenderCore))(
                    left, top, right - 20, bottom);
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawLine, (&DAT_PencilRenderCore))(
                    left - 1, top - 1, right + 1, top - 1, COL_VERY_SOFT_YELLOW.shortValue);
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawLine, (&DAT_PencilRenderCore))(
                    left - 1, bottom + 1, right + 1, bottom + 1, COL_VERY_SOFT_YELLOW.shortValue);
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawLine, (&DAT_PencilRenderCore))(
                    left - 1, top, left - 1, bottom, COL_VERY_SOFT_YELLOW.shortValue);
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawLine, (&DAT_PencilRenderCore))(
                    right + 1, top, right + 1, bottom, COL_VERY_SOFT_YELLOW.shortValue);
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawLine, (&DAT_PencilRenderCore))(
                    right - 20, top, right - 20, bottom, COL_VERY_SOFT_YELLOW.shortValue);
            }
            if (DAT_GameCore.activeMenuTab.tabType == OpenSHC::UI::Enums::BASMTT_BARRACKS_OR_MPMENU_MODEM) {
                // the modem's box below it, drawn the same way, from its own four edges: with y moved on to the
                // bottom and x to the outline's right edge, the box's top and left edge get each other's registers
                int const left = x + 40;
                int const top = y + 265;
                int const right = x + 460;
                int const bottom = y + 345;
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::dimBox, (&DAT_PencilRenderCore))(
                    left, top, right - 20, bottom);
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawLine, (&DAT_PencilRenderCore))(
                    left - 1, top - 1, right + 1, top - 1, COL_VERY_SOFT_YELLOW.shortValue);
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawLine, (&DAT_PencilRenderCore))(
                    left - 1, bottom + 1, right + 1, bottom + 1, COL_VERY_SOFT_YELLOW.shortValue);
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawLine, (&DAT_PencilRenderCore))(
                    left - 1, top, left - 1, bottom, COL_VERY_SOFT_YELLOW.shortValue);
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawLine, (&DAT_PencilRenderCore))(
                    right + 1, top, right + 1, bottom, COL_VERY_SOFT_YELLOW.shortValue);
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawLine, (&DAT_PencilRenderCore))(
                    right - 20, top, right - 20, bottom, COL_VERY_SOFT_YELLOW.shortValue);
            }
        }
    }
}
}
