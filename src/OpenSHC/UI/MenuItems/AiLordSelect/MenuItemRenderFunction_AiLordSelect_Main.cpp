#include "../AiLordSelect.func.hpp"

#include "OpenSHC/UI/Drawing/TextureRenderCore.func.hpp"
#include "OpenSHC/UI/MenuItems/General.func.hpp"
#include "OpenSHC/DE/SHCDE/eGM.hpp"
#include "OpenSHC/IO/Graphics/GmID.hpp"

#include "OpenSHC/Globals/DAT_ButtonCurrentlyInteracting.hpp"
#include "OpenSHC/Globals/DAT_ButtonUnknownZero.hpp"
#include "OpenSHC/Globals/DAT_ButtonX.hpp"
#include "OpenSHC/Globals/DAT_ButtonY.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_LobbyAddAICurrentlyHoveredAI.hpp"
#include "OpenSHC/Globals/DAT_TextureRenderCoreObject.hpp"

namespace OpenSHC {
namespace UI {
    namespace MenuItems {

        // FUNCTION: STRONGHOLDCRUSADER 0x004AE950
        void AiLordSelect::MenuItemRenderFunction_AiLordSelect_Main(int buttonID, ...)
        {
            if (buttonID == 100) {
                MACRO_CALL(OpenSHC::UI::MenuItems::General_Func::
                        MenuItemRenderFunction_General_RenderCurrentButtonWithPossibleAlphaTexOnScreenMenuSurface)();
                return;
            }
            if (buttonID == 1) {
                DAT_LobbyAddAICurrentlyHoveredAI = 0;
            }
            if (buttonID > DAT_GameCore.numOfAIsWithCastleUnk) {
                DAT_ButtonUnknownZero = 1;
                return;
            }
            int const lordID = DAT_GameCore.arrayOfLordIdsWithAIVsUnk[buttonID - 1];
            MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::renderGM, (&DAT_TextureRenderCoreObject))(
                OpenSHC::DE::SHCDE::GM_INTERFACE_ICONS2, 555, DAT_ButtonX, DAT_ButtonY);
            MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::renderGM, (&DAT_TextureRenderCoreObject))(
                OpenSHC::DE::SHCDE::GM_INTERFACE_ICONS2, lordID + 522, DAT_ButtonX, DAT_ButtonY);
            if (!DAT_ButtonCurrentlyInteracting) {
                return;
            }
            MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::renderGMWithAlphaMask,
                (&DAT_TextureRenderCoreObject))(OpenSHC::IO::Graphics::GID_INTERFACE_ICONS_2, 514,
                DAT_ButtonX - 6, DAT_ButtonY - 6, OpenSHC::IO::Graphics::GID_INTERFACE_ICONS_2, 513,
                0);
            DAT_LobbyAddAICurrentlyHoveredAI = lordID;
        }

    }
}
}
