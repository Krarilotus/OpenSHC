#include "../TextEditorState.func.hpp"

#include "OpenSHC/UI/Drawing/TextureRenderCore.func.hpp"

#include "OpenSHC/Globals/DAT_PencilRenderCore.hpp"
#include "OpenSHC/Globals/DAT_TextManagerObject.hpp"
#include "OpenSHC/Globals/DAT_TextureRenderCoreObject.hpp"

namespace OpenSHC {
namespace Text {

    // FUNCTION: STRONGHOLDCRUSADER 0x004613E0
    void TextEditorState::setTextRenderingLogic()
    {
        if (this->helpDialogVariant != 1) {
            MACRO_CALL_MEMBER(UI::Drawing::TextureRenderCore_Func::setRenderingRect, (&DAT_TextureRenderCoreObject))(
                this->dialogContentX, this->dialogContentY, this->dialogContentWidth + this->dialogContentX,
                this->dialogContentHeight + this->dialogContentY);
            MACRO_CALL_MEMBER(
                UI::Drawing::TextureRenderCore_Func::setScreenMenuSurfaceHeightRange, (&DAT_TextureRenderCoreObject))(
                this->dialogContentY, this->dialogContentHeight + this->dialogContentY);
            DAT_TextureRenderCoreObject.drawBufferChoiceValue = Rendering::Enums::RT_SCREEN_MENU;
        } else {
            MACRO_CALL_MEMBER(UI::Drawing::TextureRenderCore_Func::setRenderingRect, (&DAT_TextureRenderCoreObject))(
                this->dialogContentX, this->dialogContentY, this->dialogContentWidth + this->dialogContentX,
                this->dialogContentHeight + this->dialogContentY);
            MACRO_CALL_MEMBER(
                UI::Drawing::TextureRenderCore_Func::setMapSurfaceHeightRange, (&DAT_TextureRenderCoreObject))(
                this->dialogContentY, this->dialogContentHeight + this->dialogContentY);
            DAT_TextManagerObject.textSurfaceTarget = Rendering::Enums::RT_MAP_GAME;
            DAT_PencilRenderCore.surfaceTarget = Rendering::Enums::RT_MAP_GAME;
            DAT_TextureRenderCoreObject.currentRenderSurfaceIdentifierUnk_0x8 = Rendering::Enums::RT_MAP_GAME;
        }
        MACRO_CALL_MEMBER(TextEditorState_Func::processHelpRichTextTokens, this)(TRUE);
        MACRO_CALL_MEMBER(TextEditorState_Func::renderHelpImageHotspots, this)();
        if (this->helpDialogVariant != 1) {
            DAT_TextureRenderCoreObject.drawBufferChoiceValue = Rendering::Enums::RT_MAP_GAME;
            MACRO_CALL_MEMBER(UI::Drawing::TextureRenderCore_Func::setScreenMenuSurfaceHeightRangeToResolution,
                (&DAT_TextureRenderCoreObject))();
            MACRO_CALL_MEMBER(UI::Drawing::TextureRenderCore_Func::setRenderingRectToGameResolution,
                (&DAT_TextureRenderCoreObject))();
        } else {
            MACRO_CALL_MEMBER(
                UI::Drawing::TextureRenderCore_Func::setMapSurfaceHeightRangeUnk, (&DAT_TextureRenderCoreObject))();
            MACRO_CALL_MEMBER(UI::Drawing::TextureRenderCore_Func::setRenderingRectToGameResolution,
                (&DAT_TextureRenderCoreObject))();
            DAT_TextManagerObject.textSurfaceTarget = Rendering::Enums::RT_SCREEN_MENU;
            DAT_PencilRenderCore.surfaceTarget = Rendering::Enums::RT_SCREEN_MENU;
            DAT_TextureRenderCoreObject.currentRenderSurfaceIdentifierUnk_0x8
                = Rendering::Enums::RT_SCREEN_MENU;
        }
    }

}
}
