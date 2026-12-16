#include "../Credits.func.hpp"

#include "OpenSHC/Text/TextEditorState.func.hpp"
#include "OpenSHC/UI/Drawing/PencilRenderCore.func.hpp"
#include "OpenSHC/UI/Drawing/TextureRenderCore.func.hpp"
#include "OpenSHC/UI/Helpers.func.hpp"
#include "OpenSHC/string-literals.hpp"

#include "OpenSHC/Globals/COL_BLACK.hpp"
#include "OpenSHC/Globals/DAT_00b95b3c.hpp"
#include "OpenSHC/Globals/DAT_00b95b70.hpp"
#include "OpenSHC/Globals/DAT_00b9610c.hpp"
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

            // FUNCTION: STRONGHOLDCRUSADER 0x004261E0
            void MenuView_Credits_Prepare()
            {
                if (INT_00b95954 == 0) {
                    // each arm resets the loaded pictures itself (one store in front of the test loses the match)
                    DAT_TextureRenderCoreObject.totalLoadedGfx = 0;
                    // "credits_1.tgx"
                    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::loadGfxFile,
                        (&DAT_TextureRenderCoreObject))(s_credits_1_tgx_005a20e8);
                    // "credits_2.tgx"
                    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::loadGfxFile,
                        (&DAT_TextureRenderCoreObject))(s_credits_2_tgx_005a20d8);
                    // "credits_3.tgx"
                    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::loadGfxFile,
                        (&DAT_TextureRenderCoreObject))(s_credits_3_tgx_005a20c8);
                    // "credits_4.tgx"
                    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::loadGfxFile,
                        (&DAT_TextureRenderCoreObject))(s_credits_4_tgx_005a20b8);
                } else {
                    DAT_TextureRenderCoreObject.totalLoadedGfx = 0;
                    // "end_credit.tgx"
                    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::loadGfxFile,
                        (&DAT_TextureRenderCoreObject))(s_end_credit_tgx_005a20a8);
                }
                // "credits.hlp"
                MACRO_CALL_MEMBER(
                    OpenSHC::Text::TextEditorState_Func::openCreditsScrollDialog, (&DAT_TextEditorState))(
                    MACRO_CALL_MEMBER(OpenSHC::Text::TextEditorState_Func::findOrAddHelpSectionName,
                        (&DAT_TextEditorState))((char*)s_credits_hlp_005a209c));
                DAT_TextEditorState.helpContentScrollOffsetY = -600;
                DAT_00b95b3c = 0;
                INT_00b960d0 = timeGetTime();
                DAT_00b95b70 = 0;
                DAT_00b9610c = 1;
                MACRO_CALL(OpenSHC::UI::Helpers_Func::LoadTGX_shc_back)();
                INT_00b960d4 = timeGetTime();
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawColorBox, (&DAT_PencilRenderCore))(
                    0, 0, DAT_WindowAndDirectDraw.resolutionX, DAT_WindowAndDirectDraw.resolutionY,
                    COL_BLACK.shortValue);
            }

        }
    }
}
}
