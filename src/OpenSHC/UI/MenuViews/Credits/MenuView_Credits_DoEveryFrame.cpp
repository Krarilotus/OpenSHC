#include "../Credits.func.hpp"

#include "OpenSHC/Game/GameCore.func.hpp"
#include "OpenSHC/Text/TextEditorState.func.hpp"
#include "OpenSHC/UI/Drawing/PencilRenderCore.func.hpp"
#include "OpenSHC/UI/Drawing/TextureRenderCore.func.hpp"
#include "OpenSHC/UI/MenuModalComposition.func.hpp"
#include "OpenSHC/UI/Enums/MenuModalType.hpp"
#include "OpenSHC/UI/Enums/MenuViewType.hpp"

#include "OpenSHC/Globals/DAT_00b95b3c.hpp"
#include "OpenSHC/Globals/DAT_00b95b70.hpp"
#include "OpenSHC/Globals/DAT_00b9610c.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_MenuHandlerState.hpp"
#include "OpenSHC/Globals/DAT_MenuModalComposition1.hpp"
#include "OpenSHC/Globals/DAT_ModifierKeyState.hpp"
#include "OpenSHC/Globals/DAT_MouseState.hpp"
#include "OpenSHC/Globals/DAT_PencilRenderCore.hpp"
#include "OpenSHC/Globals/DAT_TextEditorState.hpp"
#include "OpenSHC/Globals/DAT_TextureRenderCoreObject.hpp"
#include "OpenSHC/Globals/DAT_WindowAndDirectDraw.hpp"
#include "OpenSHC/Globals/INT_00b95954.hpp"
#include "OpenSHC/Globals/INT_00b960d0.hpp"
#include "OpenSHC/Globals/INT_00b960d4.hpp"

namespace OpenSHC {
namespace UI {
    namespace MenuViews {
        namespace Credits {

            // FUNCTION: STRONGHOLDCRUSADER 0x00426340
            void MenuView_Credits_DoEveryFrame()
            {
                DWORD now = timeGetTime();
                if ((int)DAT_00b9610c > 0) {
                    int fade = (int)(now - INT_00b960d0) / 50;
                    DAT_TextEditorState.pendingCreditsFadeBorder = TRUE;
                    DAT_00b95b70 = fade;
                    if (fade >= 32) {
                        DAT_00b9610c = 0;
                        INT_00b960d0 = now;
                    }
                } else if ((int)DAT_00b9610c < 0) {
                    int fade = 32 - (int)(now - INT_00b960d0) / 50;
                    DAT_TextEditorState.pendingCreditsFadeBorder = TRUE;
                    DAT_00b95b70 = fade;
                    if (fade <= 0) {
                        INT_00b960d0 = now;
                        DAT_00b9610c = 1;
                        DAT_00b95b70 = 0;
                        DAT_00b95b3c += 1;
                        if ((int)DAT_00b95b3c >= 4) {
                            DAT_00b95b3c = 0;
                        }
                    }
                } else if ((int)(now - INT_00b960d0) > 20000 && INT_00b95954 == 0) {
                    DAT_00b9610c = -1;
                    INT_00b960d0 = now;
                }
                if (GetAsyncKeyState(VK_DOWN)) {
                    if (DAT_ModifierKeyState.shift != 0) {
                        INT_00b960d4 -= 200;
                    } else {
                        INT_00b960d4 -= 60;
                    }
                }
                int scrollOffset = (int)(now - INT_00b960d4) / 30 - 600;
                if (scrollOffset != DAT_TextEditorState.helpContentScrollOffsetY) {
                    DAT_TextEditorState.helpContentScrollOffsetY = scrollOffset;
                    if (scrollOffset > DAT_TextEditorState.topVisibleLineIndex) {
                        DAT_TextEditorState.helpContentScrollOffsetY = -600;
                        INT_00b960d4 = now;
                    }
                    DAT_TextEditorState.pendingCreditsFadeBorder = TRUE;
                }
                if (DAT_TextEditorState.pendingCreditsFadeBorder != FALSE) {
                    MACRO_CALL_MEMBER(UI::Drawing::TextureRenderCore_Func::drawGfxOnFlaggedSurface,
                        (&DAT_TextureRenderCoreObject))(DAT_00b95b3c,
                        (DAT_WindowAndDirectDraw.resolutionX
                            - DAT_TextureRenderCoreObject.loadedGfxArray[0].width)
                            / 2,
                        (DAT_WindowAndDirectDraw.resolutionY
                            - DAT_TextureRenderCoreObject.loadedGfxArray[0].height)
                            / 2);
                    if ((int)DAT_00b95b70 < 32) {
                        timeGetTime();
                        if (INT_00b95954 == 0) {
                            MACRO_CALL_MEMBER(UI::Drawing::PencilRenderCore_Func::drawBlendedBlackBox,
                                (&DAT_PencilRenderCore))(DAT_MenuHandlerState.x,
                                DAT_MenuHandlerState.y, DAT_MenuHandlerState.x + 800,
                                DAT_MenuHandlerState.y + 600, DAT_00b95b70);
                        } else {
                            MACRO_CALL_MEMBER(UI::Drawing::PencilRenderCore_Func::drawBlendedBlackBox,
                                (&DAT_PencilRenderCore))(0, 0, DAT_WindowAndDirectDraw.resolutionX / 2,
                                DAT_WindowAndDirectDraw.resolutionY, DAT_00b95b70);
                        }
                    }
                }
                if (DAT_MouseState.leftClickStart != 0) {
                    MACRO_CALL_MEMBER(
                        Text::TextEditorState_Func::closeHelpDialogAndReturnToMenu, (&DAT_TextEditorState))();
                    MACRO_CALL_MEMBER(Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                        UI::Enums::MVT_MAIN_MENU, 0);
                    MACRO_CALL_MEMBER(UI::MenuModalComposition_Func::activateModalDialog,
                        (&DAT_MenuModalComposition1))(UI::Enums::MMT_NONE, FALSE);
                }
            }

        }
    }
}
}
