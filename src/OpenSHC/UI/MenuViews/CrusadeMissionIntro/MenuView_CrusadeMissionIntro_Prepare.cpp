#include "../CrusadeMissionIntro.func.hpp"

#include "OpenSHC/UI/Drawing/TextureRenderCore.func.hpp"
#include "OpenSHC/UI/Helpers.func.hpp"
#include "OpenSHC/string-literals.hpp"

#include "OpenSHC/Globals/DAT_MissionDefinedData.hpp"
#include "OpenSHC/Globals/DAT_TextureRenderCoreObject.hpp"
#include "OpenSHC/Globals/INT_00eb9ae8.hpp"

namespace OpenSHC {
namespace UI {
    namespace MenuViews {
        namespace CrusadeMissionIntro {

            // FUNCTION: STRONGHOLDCRUSADER 0x004D8AB0
            void MenuView_CrusadeMissionIntro_Prepare()
            {
                DAT_TextureRenderCoreObject.totalLoadedGfx = 0;
                // "skirmish_background.tgx"
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::loadGfxFile,
                    (&DAT_TextureRenderCoreObject))(s_skirmish_background_tgx_005aaf8c);
                MACRO_CALL(OpenSHC::UI::Helpers_Func::LoadTGX_shc_back)();
                INT_00eb9ae8 = 0;
                DAT_MissionDefinedData.field_0xaf8 = true;
            }

        }
    }
}
}
