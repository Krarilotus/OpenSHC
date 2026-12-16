#include "../GameCore.func.hpp"

#include "OpenSHC/Game/GameStateStructures.func.hpp"
#include "OpenSHC/Input/MouseState.func.hpp"
#include "OpenSHC/Rendering/ViewportRenderState.func.hpp"
#include "OpenSHC/UI/BottomLeftTextDisplayState.func.hpp"
#include "OpenSHC/UI/Drawing/TextureRenderCore.func.hpp"
#include "OpenSHC/UI/MenuHandlerState.func.hpp"

#include "OpenSHC/Globals/DAT_BottomLeftTextDisplayState.hpp"
#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_MenuHandlerState.hpp"
#include "OpenSHC/Globals/DAT_MenuView_TriggerPrepare.hpp"
#include "OpenSHC/Globals/DAT_ModifierKeyState.hpp"
#include "OpenSHC/Globals/DAT_MouseState.hpp"
#include "OpenSHC/Globals/DAT_TextureRenderCoreObject.hpp"
#include "OpenSHC/Globals/DAT_UIDragDropDefinedData.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"
#include "OpenSHC/Globals/DAT_WindowAndDirectDraw.hpp"

namespace OpenSHC {
namespace Game {

    // FUNCTION: STRONGHOLDCRUSADER 0x0046B980
    void GameCore::processMenuViewSwitch()
    {
        if (this->menuSwitchDelay != -1) {
            if (this->menuSwitchDelay != 0 && timeGetTime() - this->menuRenderMoment < (uint)this->menuSwitchDelay) {
                return;
            }

            DAT_BuildingsState.menuSelectedBuildingID = DAT_BuildingsState.newSelectedBuildingID;
            DAT_BuildingsState.menuSelectedUnitID = DAT_BuildingsState.newSelectedUnitID;
            if (this->currentMenuViewType == this->menuViewToSwitchTo
                && this->activeMenuTab.tabType == this->menuTabToSwitchTo.tabType) {
                DAT_UIDragDropDefinedData.MenuView_TriggerInitial = TRUE;
                DAT_MenuView_TriggerPrepare = TRUE;
                this->menuSwitchDelay = -1;
                return;
            }

            if (this->menuType7_MenuItemClickHandlerUnk != NULL) {
                (*this->menuType7_MenuItemClickHandlerUnk)(0);
                this->menuType7_MenuItemClickHandlerUnk = NULL;
            }
            if (this->menuViewToSwitchTo == UI::Enums::MVT_MAIN_MENU
                && DAT_GameSynchronyState.currentGameMode == GM_SKIRMISH_SINGLE_PLAYER) {
                DAT_GameSynchronyState.currentGameMode = GM_SOLITARY;
            }

            // this code is executed when changing menus
            this->currentMenuViewType = this->menuViewToSwitchTo;
            this->activeMenuTab = this->menuTabToSwitchTo;
            MACRO_CALL_MEMBER(
                Rendering::ViewportRenderState_Func::resetupViewportThunk, (&DAT_ViewportRenderState))();
            DAT_UIDragDropDefinedData.MenuView_TriggerInitial = TRUE;
            DAT_MenuView_TriggerPrepare = TRUE;
            DAT_WindowAndDirectDraw.unk_resetViewportRelated = 2;
            MACRO_CALL_MEMBER(Input::MouseState_Func::resetMouseCursorState, (&DAT_MouseState))();
            MACRO_CALL_MEMBER(UI::MenuHandlerState_Func::setupMenuForRendering, (&DAT_MenuHandlerState))(
                (MenuViewType)this->currentMenuViewType);
            UI::Menu* const currentMenu = DAT_MenuHandlerState.currentMenu;
            currentMenu->xPosition = 0;
            currentMenu->yPosition = 0;
            DAT_MenuHandlerState.x = 0;
            DAT_MenuHandlerState.y = 0;

            // clear the bottom left text tooltip
            MACRO_CALL_MEMBER(UI::BottomLeftTextDisplayState_Func::setBottomLeftTextDisplayText,
                (&DAT_BottomLeftTextDisplayState))(0, 0, 0, 0, 50, 0);
            MACRO_CALL_MEMBER(
                UI::Drawing::TextureRenderCore_Func::setActiveMenuTabIndexToZero, (&DAT_TextureRenderCoreObject))();
            this->menuSwitchDelay = -1;
            if (this->currentMenuViewType == UI::Enums::MVT_MAP_EDITOR_LANDSCAPING) {
                DAT_GameCore.currentlyInGameUnk_0xa4 = TRUE;
            }
        }

        if (this->newPlayerID == 0) {
            return;
        }

        for (int i = 0; i < 9; ++i) {
            DAT_GameSynchronyState.currentPlayerFullIDArray[i] = -1;
        }
        DAT_GameSynchronyState.currentPlayerFullIDArray[this->newPlayerID] = 1;
        if (DAT_ModifierKeyState.shift) {
            MACRO_CALL_MEMBER(GameStateStructures_Func::changePlayerOwnership, (&DAT_GameState))(
                DAT_GameSynchronyState.currentPlayerSlotID, this->newPlayerID);
        }
        DAT_GameSynchronyState.currentPlayerSlotID = this->newPlayerID;
        this->newPlayerID = 0;
    }

}
}
