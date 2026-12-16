#include "../OptionsMenu.func.hpp"

#include "OpenSHC/Text/UserTextHandler.func.hpp"
#include "OpenSHC/UI/MenuTextInputState.func.hpp"
#include "OpenSHC/Text/TextArrayIndexType.hpp"
#include "OpenSHC/UI/Enums/MenuModalType.hpp"

#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_MenuTextInputState.hpp"
#include "OpenSHC/Globals/DAT_MouseState.hpp"
#include "OpenSHC/Globals/DAT_ScrollingHandler.hpp"
#include "OpenSHC/Globals/DAT_SoundSystemState.hpp"
#include "OpenSHC/Globals/DAT_UserTextHandlerState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"
#include "OpenSHC/Globals/DAT_WindowAndDirectDraw.hpp"

namespace OpenSHC {
namespace UI {
    namespace MenuItems {

        // FUNCTION: STRONGHOLDCRUSADER 0x00493BD0
        void OptionsMenu::MenuItemActionHandler_OptionsMenu_SubOptionsButtons(int button, ...)
        {
            switch (button) {
            case 25:
                DAT_MenuTextInputState.pendingGameSpeedLevel = DAT_GameCore.gameSpeedLevel;
                DAT_MenuTextInputState.pendingSettingBubbleHelp = DAT_GameCore.settingBubbleHelp;
                DAT_MenuTextInputState.pendingUnusedOption1 = DAT_GameCore.unusedOption1;
                MACRO_CALL_MEMBER(OpenSHC::UI::MenuTextInputState_Func::activateModalDialogAndClearText,
                    (&DAT_MenuTextInputState))(OpenSHC::UI::Enums::MMT_GAMEPLAY_OPTIONS);
                return;
            case 4:
                DAT_MenuTextInputState.menuCurrentlySelectedResolution
                    = DAT_WindowAndDirectDraw.currentGameResolution;
                DAT_MenuTextInputState.unknownZoomRelatedFlag01
                    = DAT_ViewportRenderState.viewportState.isZoomedOutUnk;
                DAT_MenuTextInputState.menuScrollSpeedSetting
                    = DAT_ScrollingHandler.scrollSpeedSetting_0x38;
                MACRO_CALL_MEMBER(OpenSHC::UI::MenuTextInputState_Func::activateModalDialogAndClearText,
                    (&DAT_MenuTextInputState))(OpenSHC::UI::Enums::MMT_VIDEO_OPTIONS);
                DAT_MenuTextInputState.menuCursorType = DAT_MouseState.cursorType;
                return;
            case 5:
                DAT_MenuTextInputState.DAT_GenieVoiceActiveMenuVar = DAT_GameCore.genieVoiceActive;
                DAT_MenuTextInputState.DAT_SoundActiveMenuVar
                    = (BOOLEnum)DAT_SoundSystemState.soundActiveUnk_0x0;
                DAT_MenuTextInputState.pendingStreamVolume0 = DAT_SoundSystemState.streamVolume[0];
                DAT_MenuTextInputState.pendingStreamVolume1 = DAT_SoundSystemState.streamVolume[1];
                DAT_MenuTextInputState.pendingStreamVolume3 = DAT_SoundSystemState.streamVolume[3];
                MACRO_CALL_MEMBER(OpenSHC::UI::MenuTextInputState_Func::activateModalDialogAndClearText,
                    (&DAT_MenuTextInputState))(OpenSHC::UI::Enums::MMT_SOUND_OPTIONS);
                return;
            case 45:
                DAT_UserTextHandlerState.allowUserTextInput = FALSE;
                MACRO_CALL_MEMBER(OpenSHC::Text::UserTextHandler_Func::resetToTextIndex, (&DAT_UserTextHandlerState))(
                    OpenSHC::Text::TAIT_ZERO);
                MACRO_CALL_MEMBER(
                    OpenSHC::Text::UserTextHandler_Func::moveCursorToEnd, (&DAT_UserTextHandlerState))();
                DAT_UserTextHandlerState.allowUserTextInput = TRUE;
                MACRO_CALL_MEMBER(OpenSHC::UI::MenuTextInputState_Func::activateModalDialogAndClearText,
                    (&DAT_MenuTextInputState))(OpenSHC::UI::Enums::MMT_IDENTITY_OPTIONS);
                return;
            case 6:
                MACRO_CALL_MEMBER(OpenSHC::UI::MenuTextInputState_Func::activateModalDialogAndClearText,
                    (&DAT_MenuTextInputState))(OpenSHC::UI::Enums::MMT_NETWORK_OPTIONS);
                return;
            case 17:
                MACRO_CALL_MEMBER(OpenSHC::UI::MenuTextInputState_Func::popModalDialog, (&DAT_MenuTextInputState))();
                return;
            }
        }

    }
}
}
