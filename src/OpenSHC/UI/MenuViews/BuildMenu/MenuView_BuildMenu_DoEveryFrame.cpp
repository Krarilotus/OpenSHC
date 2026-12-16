#include "../BuildMenu.func.hpp"

#include "OpenSHC/UI/DisplayElements.func.hpp"
#include "OpenSHC/UI/Drawing/PencilRenderCore.func.hpp"
#include "OpenSHC/UI/Drawing/TextureRenderCore.func.hpp"
#include "OpenSHC/UI/MenuHandlerState.func.hpp"
#include "OpenSHC/UI/MinimapViewState.func.hpp"
#include "OpenSHC/DE/SHCDE/eGM.hpp"
#include "OpenSHC/IO/Graphics/GmID.hpp"
#include "OpenSHC/Rendering/Enums/RenderTarget.hpp"
#include "OpenSHC/Rendering/ScreenResolutionEnum.hpp"
#include "OpenSHC/UI/Enums/BuildMenuTabType.hpp"
#include "OpenSHC/UI/Enums/DisplayElementID.hpp"

#include "OpenSHC/Globals/COL_MAGENTA.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_MenuHandlerState.hpp"
#include "OpenSHC/Globals/DAT_MinimapViewState.hpp"
#include "OpenSHC/Globals/DAT_PencilRenderCore.hpp"
#include "OpenSHC/Globals/DAT_TextureRenderCoreObject.hpp"
#include "OpenSHC/Globals/DAT_WindowAndDirectDraw.hpp"

namespace OpenSHC {
namespace UI {
    namespace MenuViews {

        // FUNCTION: STRONGHOLDCRUSADER 0x00433030
        void BuildMenu::MenuView_BuildMenu_DoEveryFrame()
        {
            if (DAT_GameCore.activeMenuTab.buildMenuTab != OpenSHC::UI::Enums::BMTT_MENU_HIDDEN
                && DAT_GameCore.activeMenuTab.buildMenuTab != OpenSHC::UI::Enums::BMTT_UNKNOWN_62) {
                if (DAT_MinimapViewState.field_0xc == 0) {
                    DAT_WindowAndDirectDraw.unk_resetViewportRelated = 2;
                }
                if (DAT_MenuHandlerState.isBuildMenuTransitioning_0x18) {
                    MACRO_CALL_MEMBER(OpenSHC::UI::MenuHandlerState_Func::computeBuildMenuTransitionShift,
                        (&DAT_MenuHandlerState))();
                }
                if (DAT_WindowAndDirectDraw.unk_resetViewportRelated == 2) {
                    DAT_TextureRenderCoreObject.drawBufferChoiceValue
                        = OpenSHC::Rendering::Enums::RT_SCREEN_MENU;
                    if (DAT_WindowAndDirectDraw.currentGameResolution == OpenSHC::Rendering::SRE_640x480) {
                        MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::renderGM,
                            (&DAT_TextureRenderCoreObject))(OpenSHC::DE::SHCDE::GM_INTERFACE_PANELS, 2,
                            DAT_MenuHandlerState.x, DAT_MenuHandlerState.y + 472);
                    } else {
                        MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawColorBox,
                            (&DAT_PencilRenderCore))(DAT_MenuHandlerState.x,
                            DAT_MenuHandlerState.y + 406, DAT_MenuHandlerState.x + 799,
                            DAT_MenuHandlerState.y + 471, COL_MAGENTA.shortValue);
                        if (DAT_GameCore.activeMenuTab.buildMenuTab == OpenSHC::UI::Enums::BMTT_SOLDIERS) {
                            MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::renderGM,
                                (&DAT_TextureRenderCoreObject))(OpenSHC::DE::SHCDE::GM_INTERFACE_PANELS, 5,
                                DAT_MenuHandlerState.x, DAT_MenuHandlerState.y + 445);
                        } else {
                            MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::renderGM,
                                (&DAT_TextureRenderCoreObject))(OpenSHC::DE::SHCDE::GM_INTERFACE_PANELS, 1,
                                DAT_MenuHandlerState.x, DAT_MenuHandlerState.y + 450);
                            MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::setRenderingRect,
                                (&DAT_TextureRenderCoreObject))(DAT_MenuHandlerState.x + 17,
                                DAT_MenuHandlerState.y + 473, DAT_MenuHandlerState.x + 513,
                                DAT_MenuHandlerState.y + 576);
                            MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::drawTgxGmOnFlaggedSurface,
                                (&DAT_TextureRenderCoreObject))(OpenSHC::IO::Graphics::GID_INTERFACE_BUTTONS, 7,
                                DAT_MenuHandlerState.x
                                    - DAT_MenuHandlerState.buildMenuBackgroundLeftShift_0x24 + 17,
                                DAT_MenuHandlerState.y + 473);
                            MACRO_CALL_MEMBER(
                                OpenSHC::UI::Drawing::TextureRenderCore_Func::setRenderingRectToGameResolution,
                                (&DAT_TextureRenderCoreObject))();
                        }
                    }
                    DAT_TextureRenderCoreObject.drawBufferChoiceValue
                        = OpenSHC::Rendering::Enums::RT_MAP_GAME;
                }
                DAT_MinimapViewState.needsRedraw = TRUE;
                if (!DAT_GameCore.isBinkVideoPlaying) {
                    MACRO_CALL_MEMBER(
                        OpenSHC::UI::MinimapViewState_Func::renderMinimapMain, (&DAT_MinimapViewState))();
                }
            }
            if (DAT_GameCore.isVictoryOrDefeatUnk != 0) {
                DAT_GameCore.isVictoryOrDefeatUnk = 0;
                DAT_GameState.mapAndTime.gameOver = TRUE;
                DAT_GameState.mapAndTime.gameOverTime = timeGetTime() - 6000;
                DAT_GameState.mapAndTime.playerIsAlive[DAT_GameSynchronyState.currentPlayerSlotID]
                    = 1;
                DAT_GameCore.skipStoreSKMasters = 1;
                MACRO_CALL(OpenSHC::UI::DisplayElements_Func::CheckDisplayElementByIDAndSetForUnlimitedDisplay)(
                    OpenSHC::UI::Enums::DEID_WIN_DEFEAT_WINDOW, 1);
            }
        }

    }
}
}
