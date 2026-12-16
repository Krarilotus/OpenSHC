#include "../TextEditorState.func.hpp"

#include "OpenSHC/UI/Drawing/PencilRenderCore.func.hpp"

#include "OpenSHC/Globals/COL_BLACK.hpp"
#include "OpenSHC/Globals/COL_DARK_CYAN_GREY.hpp"
#include "OpenSHC/Globals/COL_VERY_DARK_GREY.hpp"
#include "OpenSHC/Globals/DAT_PencilRenderCore.hpp"
#include "OpenSHC/Globals/DAT_TextManagerObject.hpp"
#include "OpenSHC/Globals/DAT_TextureRenderCoreObject.hpp"

namespace OpenSHC {
namespace Text {

    // FUNCTION: STRONGHOLDCRUSADER 0x0045D740
    void TextEditorState::drawHelpWindowBackground()
    {
        if (this->helpDialogVariant != 1) {
            DAT_TextureRenderCoreObject.drawBufferChoiceValue = Rendering::Enums::RT_SCREEN_MENU;
        } else {
            DAT_TextManagerObject.textSurfaceTarget = Rendering::Enums::RT_MAP_GAME;
            DAT_PencilRenderCore.surfaceTarget = Rendering::Enums::RT_MAP_GAME;
        }
        if (this->isCustomTextMode) {
            MACRO_CALL_MEMBER(UI::Drawing::PencilRenderCore_Func::drawBoxWithRoundedEdges, (&DAT_PencilRenderCore))(
                this->dialogX, this->dialogY, this->dialogWidth + this->dialogX, this->dialogHeight + this->dialogY,
                UI::Enums::RBERL_SLIGHT);
        } else if (!this->useAlternateHelpTab) {
            MACRO_CALL_MEMBER(UI::Drawing::PencilRenderCore_Func::drawColorBox, (&DAT_PencilRenderCore))(
                this->dialogX, this->dialogY, this->dialogWidth + this->dialogX, this->dialogHeight + this->dialogY,
                COL_BLACK.shortValue);
        } else if (this->helpDialogVariant != 2) {
            MACRO_CALL_MEMBER(UI::Drawing::PencilRenderCore_Func::drawColorBox, (&DAT_PencilRenderCore))(
                this->dialogX, this->dialogY, this->dialogWidth + this->dialogX, this->dialogHeight + this->dialogY,
                COL_VERY_DARK_GREY.shortValue);
            MACRO_CALL_MEMBER(UI::Drawing::PencilRenderCore_Func::drawColorBox, (&DAT_PencilRenderCore))(
                this->dialogContentX, this->dialogContentY, this->dialogContentWidth + this->dialogContentX,
                this->dialogContentHeight + this->dialogContentY, COL_BLACK.shortValue);
            MACRO_CALL_MEMBER(UI::Drawing::PencilRenderCore_Func::drawColorBox, (&DAT_PencilRenderCore))(
                this->dialogX, this->dialogY + this->dialogHeight, this->dialogWidth + this->dialogX,
                this->dialogY + this->dialogHeight + 60, COL_DARK_CYAN_GREY.shortValue);
        }
        if (this->helpDialogVariant != 1) {
            DAT_TextureRenderCoreObject.drawBufferChoiceValue = Rendering::Enums::RT_MAP_GAME;
        } else {
            DAT_TextManagerObject.textSurfaceTarget = Rendering::Enums::RT_SCREEN_MENU;
            DAT_PencilRenderCore.surfaceTarget = Rendering::Enums::RT_SCREEN_MENU;
        }
    }

}
}
