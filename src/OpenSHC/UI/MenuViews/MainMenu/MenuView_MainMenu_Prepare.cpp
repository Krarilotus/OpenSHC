#include "../MainMenu.func.hpp"

#include "OpenSHC/UI/Drawing/TextureRenderCore.func.hpp"
#include "OpenSHC/UI/Helpers.func.hpp"
#include "OpenSHC/UI/MenuModalComposition.func.hpp"
#include "OpenSHC/Game/GameMode2.hpp"
#include "OpenSHC/UI/Enums/MenuModalType.hpp"
#include "OpenSHC/string-literals.hpp"

#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_MainMenuSwingSwordBool.hpp"
#include "OpenSHC/Globals/DAT_MenuModalComposition1.hpp"
#include "OpenSHC/Globals/DAT_MenuModalComposition2.hpp"
#include "OpenSHC/Globals/DAT_MenuModalComposition3.hpp"
#include "OpenSHC/Globals/DAT_TextureRenderCoreObject.hpp"
#include "OpenSHC/Globals/DAT_UnknownGFXIndex.hpp"
#include "OpenSHC/Globals/INT_00b95abc.hpp"

namespace OpenSHC {
namespace UI {
    namespace MenuViews {

        // FUNCTION: STRONGHOLDCRUSADER 0x00424C40
        void MainMenu::MenuView_MainMenu_Prepare()
        {
            DAT_TextureRenderCoreObject.totalLoadedGfx = 0;
            // "frontend_main.tgx"
            MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::loadGfxFile,
                (&DAT_TextureRenderCoreObject))(s_frontend_main_tgx_005a1fb0);
            // "frontend_main2.tgx"
            MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::loadGfxFile,
                (&DAT_TextureRenderCoreObject))(s_frontend_main2_tgx_005a1f9c);
            MACRO_CALL(OpenSHC::UI::Helpers_Func::LoadTGX_shc_back)();
            INT_00b95abc = -1;
            DAT_UnknownGFXIndex = 0;
            DAT_GameCore.currentlyInGameUnk_0xa4 = FALSE;
            DAT_GameCore.gameMode_2 = OpenSHC::Game::GM_CAMPAIGN_MISSION;
            DAT_MainMenuSwingSwordBool = 0;
            MACRO_CALL_MEMBER(OpenSHC::UI::MenuModalComposition_Func::activateModalDialog,
                (&DAT_MenuModalComposition1))(OpenSHC::UI::Enums::MMT_NONE, FALSE);
            MACRO_CALL_MEMBER(OpenSHC::UI::MenuModalComposition_Func::activateModalDialog,
                (&DAT_MenuModalComposition2))(OpenSHC::UI::Enums::MMT_NONE, FALSE);
            MACRO_CALL_MEMBER(OpenSHC::UI::MenuModalComposition_Func::activateModalDialog,
                (&DAT_MenuModalComposition3))(OpenSHC::UI::Enums::MMT_NONE, FALSE);
            DAT_GameState.mapAndTime.difficulty = 1;
            DAT_GameCore.missionDifficulty_3 = 1;
        }

    }
}
}
