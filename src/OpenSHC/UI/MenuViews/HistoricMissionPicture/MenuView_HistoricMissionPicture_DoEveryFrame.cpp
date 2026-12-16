#include "../HistoricMissionPicture.func.hpp"

#include "OpenSHC/Audio/SFX/SFXState.func.hpp"
#include "OpenSHC/Audio/mss/SoundSystem.func.hpp"
#include "OpenSHC/Game/GameCore.func.hpp"
#include "OpenSHC/UI/Drawing.func.hpp"
#include "OpenSHC/UI/Helpers.func.hpp"
#include "OpenSHC/Util/Timing.func.hpp"
#include "OpenSHC/UI/Enums/MenuViewType.hpp"

#include "OpenSHC/Globals/DAT_00eb0b20.hpp"
#include "OpenSHC/Globals/DAT_00ed2780.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_MouseState.hpp"
#include "OpenSHC/Globals/DAT_SFXState.hpp"
#include "OpenSHC/Globals/DAT_SoundSystemState.hpp"
#include "OpenSHC/Globals/FLOAT_00ec0834.hpp"
#include "OpenSHC/Globals/FLOAT_Between1And5.hpp"

namespace OpenSHC {
namespace UI {
    namespace MenuViews {
        namespace HistoricMissionPicture {

            // FUNCTION: STRONGHOLDCRUSADER 0x004DB600
            void MenuView_HistoricMissionPicture_DoEveryFrame()
            {
                if (!MACRO_CALL_MEMBER(Audio::MSS::SoundSystem_Func::isSampleOrStreamPlaying,
                        (&DAT_SoundSystemState))(Audio::MSS::enums::SND_STR_SFX_1Unk)) {
                    MACRO_CALL_MEMBER(Audio::SFX::SFXState_Func::playAmbientSoundStreamUnk, (&DAT_SFXState))(
                        Audio::SFX::ASFXT_WIND_0);
                }
                if (DAT_MouseState.leftClickStart != 0) {
                    if (DAT_00ed2780 == 0) {
                        FLOAT_00ec0834 = 0.0f;
                        DAT_00ed2780 = 2;
                    } else if (DAT_00ed2780 == 1) {
                        FLOAT_00ec0834 = 31.0 - FLOAT_00ec0834;
                        DAT_00ed2780 = 2;
                    }
                }
                if (MACRO_CALL(OpenSHC::Util::Timing_Func::TicksSinceCounterStart)() == 0) {
                    return;
                }
                MACRO_CALL(UI::Drawing_Func::RenderGfxHelperUnk)(0, 0, 0);
                MACRO_CALL(UI::Drawing_Func::RenderHistoryBookEdgeUnk)();
                if (DAT_00ed2780 == 0) {
                    MACRO_CALL(UI::Drawing_Func::RenderGfxHelperUnk)(DAT_00eb0b20, 62, 103);
                }
                if (DAT_00ed2780 == 1) {
                    MACRO_CALL(UI::Drawing_Func::RenderMenuGfxHelper)(
                        DAT_00eb0b20, 62, 103, 31 - (int)FLOAT_00ec0834);
                }
                if (DAT_00ed2780 == 2) {
                    MACRO_CALL(UI::Drawing_Func::RenderMenuGfxHelper)(
                        DAT_00eb0b20, 62, 103, (int)FLOAT_00ec0834);
                }
                int blendStrength = 0;
                if (DAT_00ed2780 == 1) {
                    blendStrength = 31 - (int)FLOAT_00ec0834;
                } else if (DAT_00ed2780 == 2) {
                    blendStrength = (int)FLOAT_00ec0834;
                }
                MACRO_CALL(UI::Drawing_Func::DrawLoadedMenuStringHelperWithBlending)(
                    0, 400, 70, 0, 0, 16, TRUE, blendStrength);
                MACRO_CALL(UI::Drawing_Func::DrawLoadedMenuStringHelperWithBlending)(
                    1, 400, 110, 0, 0, 16, TRUE, blendStrength);
                if (DAT_00ed2780 == 0) {
                    return;
                }
                FLOAT_00ec0834 += FLOAT_Between1And5;
                if (FLOAT_00ec0834 >= 32.0f) {
                    if (DAT_00ed2780 == 2) {
                        MACRO_CALL_MEMBER(Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                            UI::Enums::MVT_HISTORIC_MISSION_INTRO, 0);
                        FLOAT_00ec0834 = 31.0f;
                        return;
                    }
                    DAT_00ed2780 = 0;
                }
            }

        }
    }
}
}
