#include "../GameCore.func.hpp"

#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_MouseState.hpp"

namespace OpenSHC {
namespace Game {

    // FUNCTION: STRONGHOLDCRUSADER 0x00471AA0
    void GameCore::hideOrUnhideUI()
    {
        if ((DAT_GameCore.currentMenuViewType == UI::Enums::MVT_BUILD_MENU
                || DAT_GameCore.currentMenuViewType == UI::Enums::MVT_MAP_EDITOR_LANDSCAPING)
            && DAT_MouseState.selectionBoxMode == 0) {
            // hide the menu
            if (DAT_GameCore.activeMenuTab.buildMenuTab != UI::Enums::BMTT_MENU_HIDDEN
                && DAT_GameCore.activeMenuTab.buildMenuTab != 62) {
                if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_BUILD_MENU) {
                    if (DAT_GameCore.activeMenuTab.buildMenuTab == UI::Enums::BMTT_SOLDIERS) {
                        DAT_GameCore.buildmenuMenuTabToSwitchTo.buildMenuTab = 62;
                    } else {
                        MACRO_CALL_MEMBER(GameCore_Func::setTabToSwitchTo, (&DAT_GameCore))();
                        DAT_GameCore.buildmenuMenuTabToSwitchTo.buildMenuTab = UI::Enums::BMTT_MENU_HIDDEN;
                    }
                }
                if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_MAP_EDITOR_LANDSCAPING) {
                    DAT_GameCore.landscapingmenuMenuTabToSwitchTo.buildMenuTab = UI::Enums::BMTT_MENU_HIDDEN;
                }
                MACRO_CALL_MEMBER(GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                    (MenuViewType)DAT_GameCore.currentMenuViewType, 0);
                return;
            }

            // unhide the menu
            if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_BUILD_MENU) {
                if (DAT_GameCore.activeMenuTab.buildMenuTab == 62) {
                    DAT_GameCore.buildmenuMenuTabToSwitchTo.buildMenuTab = UI::Enums::BMTT_SOLDIERS;
                } else {
                    MACRO_CALL_MEMBER(GameCore_Func::swapBuildMenuTab, (&DAT_GameCore))();
                }
            }
            if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_MAP_EDITOR_LANDSCAPING) {
                DAT_GameCore.landscapingmenuMenuTabToSwitchTo
                    = DAT_GameCore.secondaryActiveMenuTabToSwitchTo;
            }
            if (DAT_GameCore.buildmenuMenuTabToSwitchTo.buildMenuTab == UI::Enums::BMTT_MENU_HIDDEN) {
                if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_BUILD_MENU) {
                    DAT_GameCore.buildmenuMenuTabToSwitchTo.buildMenuTab = UI::Enums::BMTT_CASTLE;
                }
                if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_MAP_EDITOR_LANDSCAPING) {
                    DAT_GameCore.landscapingmenuMenuTabToSwitchTo.buildMenuTab = 231;
                }
            }
            MACRO_CALL_MEMBER(GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                (MenuViewType)DAT_GameCore.currentMenuViewType, 0);
            return;
        }

        if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_BUILDING_AND_STATUS_MENU) {
            this->secondaryActiveMenuTabToSwitchTo = this->buildmenuMenuTabToSwitchTo;
            DAT_GameCore.buildmenuMenuTabToSwitchTo.buildMenuTab = UI::Enums::BMTT_MENU_HIDDEN;
            MACRO_CALL_MEMBER(GameCore_Func::switchToMenuView, (&DAT_GameCore))(UI::Enums::MVT_BUILD_MENU, 0);
        }
    }

}
}
