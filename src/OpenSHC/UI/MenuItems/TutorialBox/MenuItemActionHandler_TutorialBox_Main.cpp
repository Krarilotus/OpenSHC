#include "../TutorialBox.func.hpp"

#include "OpenSHC/Audio/MSS/SoundSystem.func.hpp"
#include "OpenSHC/Game/GameCore.func.hpp"
#include "OpenSHC/Input/MouseState.func.hpp"
#include "OpenSHC/Map/Buildings/BuildingsState.func.hpp"
#include "OpenSHC/OS.func.hpp"
#include "OpenSHC/UI/Helpers.func.hpp"
#include "OpenSHC/UI/MenuModalComposition.func.hpp"
#include "OpenSHC/UI/Tutorial.func.hpp"
#include "OpenSHC/Audio/MSS/enums/SHC_SoundStream.hpp"
#include "OpenSHC/Game/Player/Enums/BuildingEntryInfoEnum.hpp"
#include "OpenSHC/Game/Resources/ResourceType.hpp"
#include "OpenSHC/UI/Enums/MenuModalType.hpp"
#include "OpenSHC/UI/Enums/MenuViewType.hpp"
#include "OpenSHC/string-literals.hpp"

#include "OpenSHC/Globals/DAT_00df5540.hpp"
#include "OpenSHC/Globals/DAT_00df5558.hpp"
#include "OpenSHC/Globals/DAT_00df555c.hpp"
#include "OpenSHC/Globals/DAT_00df5560.hpp"
#include "OpenSHC/Globals/DAT_00df556c.hpp"
#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_DisableTutorialRestrictions.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_MenuModalComposition1.hpp"
#include "OpenSHC/Globals/DAT_MenuModalComposition2.hpp"
#include "OpenSHC/Globals/DAT_MenuModalComposition3.hpp"
#include "OpenSHC/Globals/DAT_MissionAestheticsDefinedData.hpp"
#include "OpenSHC/Globals/DAT_MouseState.hpp"
#include "OpenSHC/Globals/DAT_SoundSystemState.hpp"
#include "OpenSHC/Globals/DAT_TutorialCurrentStep.hpp"
#include "OpenSHC/Globals/DAT_VideoBikQueue.hpp"
#include "OpenSHC/Globals/INT_00df5554.hpp"

namespace OpenSHC {
namespace UI {
    namespace MenuItems {

        // FUNCTION: STRONGHOLDCRUSADER 0x004BCEC0
        void TutorialBox::MenuItemActionHandler_TutorialBox_Main(int button, ...)
        {
            if (button == 2) {
                MACRO_CALL_MEMBER(OpenSHC::Input::MouseState_Func::resetMouseState2, (&DAT_MouseState))();
                DAT_VideoBikQueue.storedMessages_0x924 = 0;
                MACRO_CALL_MEMBER(OpenSHC::UI::MenuModalComposition_Func::activateModalDialog,
                    (&DAT_MenuModalComposition1))(OpenSHC::UI::Enums::MMT_NONE, FALSE);
                MACRO_CALL_MEMBER(OpenSHC::UI::MenuModalComposition_Func::activateModalDialog,
                    (&DAT_MenuModalComposition2))(OpenSHC::UI::Enums::MMT_NONE, FALSE);
                MACRO_CALL_MEMBER(OpenSHC::UI::MenuModalComposition_Func::activateModalDialog,
                    (&DAT_MenuModalComposition3))(OpenSHC::UI::Enums::MMT_NONE, FALSE);
                MACRO_CALL_MEMBER(OpenSHC::Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                    OpenSHC::UI::Enums::MVT_MAIN_MENU, 0);
                MACRO_CALL_MEMBER(OpenSHC::Audio::MSS::SoundSystem_Func::endSoundStream, (&DAT_SoundSystemState))(
                    OpenSHC::Audio::MSS::enums::SND_STR_SPEECH_1);
                MACRO_CALL_MEMBER(OpenSHC::Audio::MSS::SoundSystem_Func::endSoundStream, (&DAT_SoundSystemState))(
                    OpenSHC::Audio::MSS::enums::SND_STR_SPEECH_2);
                return;
            }
            if (button != 1 || !DAT_00df5560 || DAT_00df5540 != 0) {
                return;
            }
            ++DAT_00df5558;
            DAT_00df5560 = FALSE;
            MACRO_CALL_MEMBER(OpenSHC::Audio::MSS::SoundSystem_Func::endSoundStream, (&DAT_SoundSystemState))(
                OpenSHC::Audio::MSS::enums::SND_STR_SPEECH_1);
            MACRO_CALL_MEMBER(OpenSHC::Audio::MSS::SoundSystem_Func::endSoundStream, (&DAT_SoundSystemState))(
                OpenSHC::Audio::MSS::enums::SND_STR_SPEECH_2);
            if (DAT_TutorialCurrentStep == 2 && DAT_00df5558 == 1
                && DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                        .buildingEntryInfos[OpenSHC::Game::Player::Enums::BEIE_KEEP]
                        .id
                    > 0) {
                DAT_00df5558 = 2;
            }
            MACRO_CALL(OpenSHC::UI::Tutorial_Func::ResetTutorialActionTrackers)();
            if (DAT_00df5558 < DAT_00df555c) {
                return;
            }
            --DAT_00df5558;
            MACRO_CALL(OpenSHC::UI::Tutorial_Func::InitTutorialStepTransition)(2);
            DAT_00df5560 = FALSE;
            // the original compares the step counters signed
            if ((int)DAT_TutorialCurrentStep >= (int)INT_00df5554 - 1) {
                DAT_DisableTutorialRestrictions = TRUE;
            }
            if (DAT_MissionAestheticsDefinedData.TutorialStepSpeechTrigger[DAT_TutorialCurrentStep]
                == 1) {
                char speechPath[32];
                // "%s%s", "fx\\speech\\"
                MACRO_CALL(OpenSHC::OS_Func::_sprintf)(speechPath, s__s_s_005aa800, s_fx_speech__005a64cc,
                    DAT_MissionAestheticsDefinedData.field_0x41e4[DAT_00df556c++][0]);
                MACRO_CALL_MEMBER(OpenSHC::Audio::MSS::SoundSystem_Func::playAmbientStreamWithLoop,
                    (&DAT_SoundSystemState))(speechPath);
                // after the last speech, 39, it plays 36 to 39 again
                if (DAT_00df556c > 39) {
                    DAT_00df556c = 36;
                }
            }
            if (DAT_TutorialCurrentStep != 14) {
                return;
            }
            // 3: no taxes, 2: normal rations
            // the slot is read at each use: with a local, the totalFood read moves above the stores
            DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID].taxesSetting
                = 3;
            DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID].taxesSetting2
                = 3;
            DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID].taxesSliderUI
                = 3;
            DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID].rationsSetting
                = 2;
            DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                .rationsSetting2 = 2;
            DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                .rationsSetting3 = 2;
            DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID].popularity
                = 10000;
            int const missingFood = 75
                - DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                      .totalFood;
            if (missingFood > 0) {
                MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::processResourceGain,
                    (&DAT_BuildingsState))(DAT_GameSynchronyState.currentPlayerSlotID,
                    OpenSHC::Game::Resources::RT_MEAT, missingFood);
            }
        }

    }
}
}
