#include "../Helpers.func.hpp"

#include "OpenSHC/Audio/SFX/SFXState.func.hpp"
#include "OpenSHC/UI/MenuItems/BuildingAndStatusMenu.func.hpp"
#include "OpenSHC/Map/Buildings/BuildingType.hpp"
#include "OpenSHC/Map/Units/UnitType.hpp"
#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"
#include "OpenSHC/string-literals.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_EnoughGoldForRequestedUnit.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_SFXState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"

namespace OpenSHC {
namespace UI {

    using WindowsHelper::Enums::BOOLEnum;

    // FUNCTION: STRONGHOLDCRUSADER 0x00439730
    void Helpers::HandleBuildingSelectionSpeech(int buildingID)
    {
        if (DAT_BuildingsState.buildings[buildingID].owner
            != DAT_GameSynchronyState.currentPlayerSlotID) {
            return;
        }
        // At most one warning is spoken when the player selects one of their buildings.
        int const buildingType = DAT_BuildingsState.buildings[buildingID].buildingType;
        if (buildingType == Map::Buildings::BT_ENGINEERSGUILD) {
            MACRO_CALL(OpenSHC::UI::MenuItems::BuildingAndStatusMenu_Func::CheckIfEnoughGoldForLadderman)();
            if (!DAT_EnoughGoldForRequestedUnit) {
                MACRO_CALL_MEMBER(Audio::SFX::SFXState_Func::playWAVSFX, (&DAT_SFXState))(
                    SFX_NotEnoughGoldForApprentices);
                return;
            }
        } else if (buildingType == Map::Buildings::BT_TUNNELERSGUILD) {
            MACRO_CALL(OpenSHC::UI::MenuItems::BuildingAndStatusMenu_Func::CheckIfEnoughGoldForTunneler)();
            if (!DAT_EnoughGoldForRequestedUnit) {
                MACRO_CALL_MEMBER(Audio::SFX::SFXState_Func::playWAVSFX, (&DAT_SFXState))(
                    SFX_NotEnoughGoldForTunneler);
                return;
            }
        } else if (buildingType >= Map::Buildings::BT_MANORHOUSE) {
            return;
        }
        if (DAT_BuildingsState.buildings[buildingID].sleeping) {
            MACRO_CALL_MEMBER(Audio::SFX::SFXState_Func::playWAVSFX, (&DAT_SFXState))(SFX_WorkHaltedMyLord);
            return;
        }
        short const employees = DAT_BuildingsState.buildings[buildingID].currentEmployeeCount;
        if (employees == 0 && DAT_BuildingsState.buildings[buildingID].currentlyNeededEmployeeCount == 0) {
            return;
        }
        short const needed = DAT_BuildingsState.buildings[buildingID].currentlyNeededEmployeeCount;
        if (needed > 0) {
            if (employees == 0) {
                MACRO_CALL_MEMBER(Audio::SFX::SFXState_Func::playWAVSFX, (&DAT_SFXState))(
                    SFX_ThisBuildingHasNoLaborSire);
                return;
            }
            if (needed == 1) {
                MACRO_CALL_MEMBER(Audio::SFX::SFXState_Func::playWAVSFX, (&DAT_SFXState))(SFX_NeedsOneMorePerson);
                return;
            }
            // Always true here, but the original tests it again.
            if (needed > 1) {
                MACRO_CALL_MEMBER(Audio::SFX::SFXState_Func::playWAVSFX, (&DAT_SFXState))(SFX_NeedsTwoMorePeople);
                return;
            }
        }
        BOOLEnum noPeasantOnTheWay = TRUE;
        for (int worker = 0; worker < employees && worker < 4; ++worker) {
            if (DAT_UnitsState.units[DAT_BuildingsState.buildings[buildingID].workerID[worker]]
                    .unitType
                == Map::Units::UT_PEASANT) {
                noPeasantOnTheWay = FALSE;
            }
        }
        if (noPeasantOnTheWay) {
            return;
        }
        if (buildingType != Map::Buildings::BT_OILSMELTER) {
            MACRO_CALL_MEMBER(Audio::SFX::SFXState_Func::playWAVSFX, (&DAT_SFXState))(SFX_APeasantIsOnHisWay);
        }
    }

}
}
