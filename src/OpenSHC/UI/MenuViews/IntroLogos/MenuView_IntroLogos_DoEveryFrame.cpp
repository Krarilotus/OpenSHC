#include "../IntroLogos.func.hpp"

#include "OpenSHC/Game/GameCore.func.hpp"
#include "OpenSHC/Text/TextManager.func.hpp"
#include "OpenSHC/UI/Drawing/PencilRenderCore.func.hpp"
#include "OpenSHC/UI/Drawing/TextureRenderCore.func.hpp"
#include "OpenSHC/DE/SHCDE/eTextSections.hpp"
#include "OpenSHC/Rendering/Colors/ColorsEnum.hpp"
#include "OpenSHC/Text/TextAlignment.hpp"
#include "OpenSHC/UI/Enums/MenuViewType.hpp"

#include "OpenSHC/Globals/COL_BLACK.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_IntroBlendStrength.hpp"
#include "OpenSHC/Globals/DAT_IntroStep.hpp"
#include "OpenSHC/Globals/DAT_IntroTimestamp.hpp"
#include "OpenSHC/Globals/DAT_IntroTransitionStep.hpp"
#include "OpenSHC/Globals/DAT_PencilRenderCore.hpp"
#include "OpenSHC/Globals/DAT_TextManagerObject.hpp"
#include "OpenSHC/Globals/DAT_TextureRenderCoreObject.hpp"
#include "OpenSHC/Globals/DAT_WindowAndDirectDraw.hpp"

namespace OpenSHC {
namespace UI {
    namespace MenuViews {

        // FUNCTION: STRONGHOLDCRUSADER 0x004247A0
        void IntroLogos::MenuView_IntroLogos_DoEveryFrame()
        {
            // the two logos, then the online-play notice on black
            if (DAT_IntroStep < 2) {
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::drawGfxOnFlaggedSurface,
                    (&DAT_TextureRenderCoreObject))(0,
                    (DAT_WindowAndDirectDraw.resolutionX
                        - DAT_TextureRenderCoreObject.loadedGfxArray[0].width)
                        / 2,
                    (DAT_WindowAndDirectDraw.resolutionY
                        - DAT_TextureRenderCoreObject.loadedGfxArray[0].height)
                        / 2);
            } else {
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawColorBox, (&DAT_PencilRenderCore))(
                    0, 0, DAT_WindowAndDirectDraw.resolutionX, DAT_WindowAndDirectDraw.resolutionY,
                    COL_BLACK.shortValue);
                int const y = DAT_WindowAndDirectDraw.resolutionY / 2 - 30;
                int const x = DAT_WindowAndDirectDraw.resolutionX / 2;
                // "Gameplay may change during online play"
                MACRO_CALL_MEMBER(OpenSHC::Text::TextManager_Func::renderTextToScreen, (&DAT_TextManagerObject))(
                    MACRO_CALL_MEMBER(OpenSHC::Text::TextManager_Func::getTextStringInGroupAtOffset,
                        (&DAT_TextManagerObject))(OpenSHC::DE::SHCDE::TEXT_GAMEPLAY_ONLINE, 0),
                    x, y, OpenSHC::Text::TTA_CENTER, OpenSHC::Rendering::Colors::COL_FFFFFF, 16, FALSE, 0);
            }
            DWORD const currentTime = timeGetTime();
            if (DAT_IntroTransitionStep == 0) {
                // fade in
                DAT_IntroBlendStrength = (int)(currentTime - DAT_IntroTimestamp) / 20;
                if (DAT_IntroBlendStrength >= 32) {
                    DAT_IntroBlendStrength = 32;
                    DAT_IntroTransitionStep = 1;
                    DAT_IntroTimestamp = timeGetTime();
                }
            } else if (DAT_IntroTransitionStep == 1) {
                // hold: 2.5 seconds, the second logo 6
                int duration = 2500;
                if (DAT_IntroStep == 1) {
                    duration = 6000;
                }
                if ((int)(currentTime - DAT_IntroTimestamp) > duration) {
                    DAT_IntroTransitionStep = 2;
                    DAT_IntroTimestamp = timeGetTime();
                }
            } else if (DAT_IntroTransitionStep == 2) {
                // fade out, then the next logo or the intro video
                DAT_IntroBlendStrength = 32 - (int)(currentTime - DAT_IntroTimestamp) / 20;
                if (DAT_IntroBlendStrength <= 0) {
                    if (DAT_IntroStep == 0) {
                        DAT_IntroTransitionStep = 0;
                        DAT_IntroBlendStrength = 0;
                        DAT_IntroStep = 1;
                        MACRO_CALL_MEMBER(OpenSHC::Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                            OpenSHC::UI::Enums::MVT_INTRO_LOGOS, 0);
                    } else if (DAT_IntroStep == 1) {
                        DAT_IntroTransitionStep = 0;
                        DAT_IntroBlendStrength = 0;
                        DAT_IntroStep = 2;
                        MACRO_CALL_MEMBER(OpenSHC::Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                            OpenSHC::UI::Enums::MVT_INTRO_LOGOS, 0);
                    } else {
                        MACRO_CALL_MEMBER(OpenSHC::Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                            OpenSHC::UI::Enums::MVT_INTRO_VIDEO, 0);
                    }
                }
            }
            if (DAT_IntroBlendStrength >= 32) {
                return;
            }
            // the original calls timeGetTime() here and drops the result
            timeGetTime();
            MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawBlendedBlackBox,
                (&DAT_PencilRenderCore))(0, 0, DAT_WindowAndDirectDraw.resolutionX,
                DAT_WindowAndDirectDraw.resolutionY, DAT_IntroBlendStrength);
        }

    }
}
}
