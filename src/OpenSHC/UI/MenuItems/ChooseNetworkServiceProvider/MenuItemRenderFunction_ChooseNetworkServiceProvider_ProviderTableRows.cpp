#include "../ChooseNetworkServiceProvider.func.hpp"

#include "OpenSHC/Text/TextManager.func.hpp"
#include "OpenSHC/UI/Drawing/PencilRenderCore.func.hpp"
#include "OpenSHC/Util/WideCharMultiByteState.func.hpp"
#include "OpenSHC/Rendering/Colors/ColorsEnum.hpp"
#include "OpenSHC/Rendering/Enums/RenderTarget.hpp"

#include "OpenSHC/Globals/DAT_ButtonCurrentlyInteracting.hpp"
#include "OpenSHC/Globals/DAT_ButtonX.hpp"
#include "OpenSHC/Globals/DAT_ButtonY.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_PencilRenderCore.hpp"
#include "OpenSHC/Globals/DAT_TextManagerObject.hpp"
#include "OpenSHC/Globals/DAT_TextureRenderCoreObject.hpp"
#include "OpenSHC/Globals/DAT_WideCharMultiByteState.hpp"

namespace OpenSHC {
namespace UI {
    namespace MenuItems {

        // FUNCTION: STRONGHOLDCRUSADER 0x0047CB30
        void ChooseNetworkServiceProvider::MenuItemRenderFunction_ChooseNetworkServiceProvider_ProviderTableRows(
            int row, ...)
        {
            DAT_TextureRenderCoreObject.drawBufferChoiceValue = OpenSHC::Rendering::Enums::RT_SCREEN_MENU;
            MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawTableCellBackground,
                (&DAT_PencilRenderCore))(row == DAT_GameSynchronyState.selectedProviderIndex, row, 0);
            DAT_TextureRenderCoreObject.drawBufferChoiceValue = OpenSHC::Rendering::Enums::RT_MAP_GAME;
            // rows past the last provider only get their background
            if (DAT_GameSynchronyState.scrollBarItemOffset + row
                >= DAT_GameSynchronyState.scrollBarItemCount) {
                return;
            }
            // set in both branches: a preset colour overridden in one costs two instructions
            uint color;
            if (row == DAT_GameSynchronyState.selectedProviderIndex
                || DAT_ButtonCurrentlyInteracting) {
                color = OpenSHC::Rendering::Colors::COL_CCFAFF;
            } else {
                color = OpenSHC::Rendering::Colors::COL_C2F0EB;
            }
            char providerName[1000];
            MACRO_CALL_MEMBER(OpenSHC::Util::WideCharMultiByteState_Func::wideCharToMultiByteComplete,
                (&DAT_WideCharMultiByteState))(providerName,
                DAT_GameSynchronyState
                    .providerNames[DAT_GameSynchronyState.scrollBarItemOffset + row]);
            DAT_TextManagerObject.field_0x30 = 1;
            MACRO_CALL_MEMBER(OpenSHC::Text::TextManager_Func::renderMultilineText5Unk, (&DAT_TextManagerObject))(
                providerName, DAT_ButtonX + 8, DAT_ButtonY + 4, 384, color, 18, 0);
        }

    }
}
}
