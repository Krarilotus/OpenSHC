#include "../StatusMenus.func.hpp"

#include "OpenSHC/Text/TextManager.func.hpp"
#include "OpenSHC/UI/Drawing/TextureRenderCore.func.hpp"
#include "OpenSHC/DE/SHCDE/eGM.hpp"
#include "OpenSHC/DE/SHCDE/eTextSections.hpp"
#include "OpenSHC/Rendering/Enums/RenderTarget.hpp"
#include "OpenSHC/Text/TextAlignment.hpp"

#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_MenuHandlerState.hpp"
#include "OpenSHC/Globals/DAT_StockpileIconsPositionNudges.hpp"
#include "OpenSHC/Globals/DAT_StockpileMenuResourceIcons.hpp"
#include "OpenSHC/Globals/DAT_StockpileMenuResourceTypes.hpp"
#include "OpenSHC/Globals/DAT_TextManagerObject.hpp"
#include "OpenSHC/Globals/DAT_TextureRenderCoreObject.hpp"

namespace OpenSHC {
namespace UI {

    // FUNCTION: STRONGHOLDCRUSADER 0x0043FD30
    void StatusMenus::RenderStatusMenu_Resources()
    {
        int const x = DAT_MenuHandlerState.x;
        int const y = DAT_MenuHandlerState.y;
        int const top = y + 507;
        int const left = x + 105;
        DAT_TextureRenderCoreObject.drawBufferChoiceValue = OpenSHC::Rendering::Enums::RT_SCREEN_MENU;
        // "Stores"
        MACRO_CALL_MEMBER(OpenSHC::Text::TextManager_Func::renderTextToScreen, (&DAT_TextManagerObject))(
            MACRO_CALL_MEMBER(OpenSHC::Text::TextManager_Func::getTextStringInGroupAtOffset,
                (&DAT_TextManagerObject))(OpenSHC::DE::SHCDE::TEXT_REPORT_BUTTONS, 6),
            x + 25, y + 467, OpenSHC::Text::TTA_LEFT, 0, 17, FALSE, 0);
        // an icon and the stock of each of the eight goods
        for (int good = 0; good < 8; ++good) {
            int const iconX = left + good * 52;
            int const amount
                = DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                      .currentResources[DAT_StockpileMenuResourceTypes[good]];
            MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::renderGM, (&DAT_TextureRenderCoreObject))(
                OpenSHC::DE::SHCDE::GM_INTERFACE_ICONS2, DAT_StockpileMenuResourceIcons[good],
                DAT_StockpileIconsPositionNudges[good].x + iconX,
                DAT_StockpileIconsPositionNudges[good].y + top);
            MACRO_CALL_MEMBER(OpenSHC::Text::TextManager_Func::renderNumberToScreen2, (&DAT_TextManagerObject))(
                amount, iconX + 12, top + 50, OpenSHC::Text::TTA_LEFT, 0, 17, FALSE, 0);
        }
        DAT_TextureRenderCoreObject.drawBufferChoiceValue = OpenSHC::Rendering::Enums::RT_MAP_GAME;
    }

}
}
