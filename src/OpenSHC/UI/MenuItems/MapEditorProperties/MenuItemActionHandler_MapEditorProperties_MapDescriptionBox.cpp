#include "../MapEditorProperties.func.hpp"

#include "OpenSHC/OS.func.hpp"
#include "OpenSHC/Text/TextEditorState.func.hpp"
#include "OpenSHC/Text/UserTextHandler.func.hpp"
#include "OpenSHC/Text/TextArrayIndexType.hpp"
#include "OpenSHC/UI/Enums/MenuModalType.hpp"

#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_MenuModalComposition1.hpp"
#include "OpenSHC/Globals/DAT_MenuTextInputState.hpp"
#include "OpenSHC/Globals/DAT_TextEditorState.hpp"
#include "OpenSHC/Globals/DAT_UserTextHandlerState.hpp"
#include "OpenSHC/Globals/INT_00b95f68.hpp"

namespace OpenSHC {
namespace UI {
    namespace MenuItems {

        // FUNCTION: STRONGHOLDCRUSADER 0x0042EDF0
        void MapEditorProperties::MenuItemActionHandler_MapEditorProperties_MapDescriptionBox(int unused, ...)
        {
            if (!DAT_GameCore.U2_mapType_singleOrMulti || !DAT_GameCore.mapLoadedForEditor
                || DAT_MenuTextInputState.currentModalDialog != UI::Enums::MMT_NO_MENU
                || DAT_MenuModalComposition1.activeModalDialogID != UI::Enums::MMT_NONE) {
                return;
            }
            INT_00b95f68 = TRUE;
            if (DAT_GameCore.showTextMessageInsteadOfEdit) {
                return;
            }
            MACRO_CALL_MEMBER(Text::UserTextHandler_Func::resetToTextIndex, (&DAT_UserTextHandlerState))(
                Text::TAIT_NINE__FILTER_B);
            DAT_TextEditorState.customTextMaxLength = 1000;
            MACRO_CALL_MEMBER(Text::TextEditorState_Func::openMapDescriptionEditorDialog, (&DAT_TextEditorState))(0);
            MACRO_CALL_MEMBER(Text::TextEditorState_Func::setCustomHelpText, (&DAT_TextEditorState))(
                DAT_GameCore.temporaryTextBufferOfSize1000, 999);
            MACRO_CALL(OS_Func::_memset)(DAT_GameCore.temporaryTextBufferOfSize1000, 0,
                sizeof(DAT_GameCore.temporaryTextBufferOfSize1000));
            DAT_GameCore.descriptionUseStringTable = FALSE;
        }

    }
}
}
