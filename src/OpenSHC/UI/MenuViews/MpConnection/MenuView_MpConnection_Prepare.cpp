#include "../MpConnection.func.hpp"

#include "OpenSHC/Synchrony/GameSynchronyState.func.hpp"
#include "OpenSHC/UI/Drawing/TextureRenderCore.func.hpp"
#include "OpenSHC/UI/Helpers.func.hpp"
#include "OpenSHC/UI/MenuModalComposition.func.hpp"
#include "OpenSHC/string-literals.hpp"

#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_MenuHandlerState.hpp"
#include "OpenSHC/Globals/DAT_MenuModalComposition1.hpp"
#include "OpenSHC/Globals/DAT_TextureRenderCoreObject.hpp"
#include "OpenSHC/Globals/DAT_WindowAndDirectDraw.hpp"

namespace OpenSHC {
namespace UI {
    namespace MenuViews {

        // FUNCTION: STRONGHOLDCRUSADER 0x00427110
        void MpConnection::MenuView_MpConnection_Prepare()
        {
            DAT_GameCore.currentlyInGameUnk_0xa4 = FALSE;
            DAT_TextureRenderCoreObject.totalLoadedGfx = 0;
            // "frontend_combat3.tgx"
            MACRO_CALL_MEMBER(UI::Drawing::TextureRenderCore_Func::loadGfxFile, (&DAT_TextureRenderCoreObject))(
                s_frontend_combat3_tgx_005a2134);
            MACRO_CALL(UI::Helpers_Func::LoadTGX_shc_back)();
            int const borderHeight = DAT_WindowAndDirectDraw.mainMenuBorderHeight;
            int const borderWidth = DAT_WindowAndDirectDraw.mainMenuBorderWidth;
            Menu* const menu = DAT_MenuHandlerState.currentMenu;
            menu->xPosition = borderWidth;
            menu->yPosition = borderHeight;
            DAT_MenuHandlerState.x = borderWidth;
            DAT_MenuHandlerState.y = borderHeight;
            MACRO_CALL_MEMBER(
                Synchrony::GameSynchronyState_Func::initializeMultiplayerLobby, (&DAT_GameSynchronyState))();
            MACRO_CALL_MEMBER(UI::MenuModalComposition_Func::activateModalDialog, (&DAT_MenuModalComposition1))(
                (UI::Enums::MenuModalType)DAT_GameSynchronyState.nextModalDialog, FALSE);
        }

    }
}
}
