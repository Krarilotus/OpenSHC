#include "../NewMapMapsize.func.hpp"

#include "OpenSHC/Game/GameCore.func.hpp"
#include "OpenSHC/Game/GameStateStructures.func.hpp"
#include "OpenSHC/Map/Buildings/BuildingsState.func.hpp"
#include "OpenSHC/Map/Navigation/PathFindingState.func.hpp"
#include "OpenSHC/Map/TileMapState.func.hpp"
#include "OpenSHC/Map/WildlifeState.func.hpp"
#include "OpenSHC/Rendering/ViewportRenderState.func.hpp"
#include "OpenSHC/UI/MinimapViewState.func.hpp"
#include "OpenSHC/Map/MapConstants.hpp"
#include "OpenSHC/Map/MapLockState.hpp"
#include "OpenSHC/UI/Enums/MenuModalType.hpp"
#include "OpenSHC/UI/Enums/MenuViewType.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_MenuModalComposition1.hpp"
#include "OpenSHC/Globals/DAT_MenuTextInputState.hpp"
#include "OpenSHC/Globals/DAT_MinimapViewState.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"
#include "OpenSHC/Globals/DAT_WildlifeState.hpp"

namespace OpenSHC {
namespace UI {
    namespace MenuItems {

        // FUNCTION: STRONGHOLDCRUSADER 0x0042F940
        void NewMapMapsize::MenuItemActionHandler_NewMapMapsize_Buttons(int button, ...)
        {
            if (DAT_MenuTextInputState.currentModalDialog != OpenSHC::UI::Enums::MMT_NO_MENU) {
                return;
            }
            if (DAT_MenuModalComposition1.activeModalDialogID != OpenSHC::UI::Enums::MMT_NONE) {
                return;
            }
            // buttons 1 to 4 make a map of that size (set after the returns: quick_diff 0.9704 -> 0.9586)
            int mapSize = OpenSHC::Map::MC_MAP_SIZE_400;
            if (button <= 0) {
                return;
            }
            if (button > 4) {
                if (button == 7) {
                    MACRO_CALL_MEMBER(OpenSHC::Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                        OpenSHC::UI::Enums::MVT_CUSTOM_SCENARIOS, 0);
                }
                return;
            }
            if (button == 1) {
                mapSize = OpenSHC::Map::MC_MAP_SIZE_160;
            } else if (button == 2) {
                mapSize = OpenSHC::Map::MC_MAP_SIZE_200;
            } else if (button == 3) {
                mapSize = OpenSHC::Map::MC_MAP_SIZE_300;
            }
            DAT_TileMapState.mapSize = mapSize;
            MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::resetHeightAndMapBorders, (&DAT_TileMapState))(
                mapSize);
            DAT_PathFindingState.toggleUpdateSeparateAreaTileMap = 1;
            MACRO_CALL_MEMBER(
                OpenSHC::Map::Navigation::PathFindingState_Func::updatePathLinkageLayerForEachBuildingAtEachTile,
                (&DAT_PathFindingState))();
            MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::updateSeparateAreaTileMap,
                (&DAT_PathFindingState))(1);
            MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::updatePathLinkageLayerForAllBuildings,
                (&DAT_BuildingsState))();
            DAT_TileMapState.forceUpdateMacroLayerFlag = 1;
            DAT_TileMapState.field_0x55487c = 200;
            MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::forceFullTileMapRedraw, (&DAT_TileMapState))();
            MACRO_CALL_MEMBER(OpenSHC::Game::GameStateStructures_Func::processGameTick, (&DAT_GameState))();
            for (int row = 0; row < 40; ++row) {
                MACRO_CALL_MEMBER(OpenSHC::Map::WildlifeState_Func::updateWildlifeGrid, (&DAT_WildlifeState))(row);
            }
            MACRO_CALL_MEMBER(OpenSHC::Map::WildlifeState_Func::updateWildlife, (&DAT_WildlifeState))();
            MACRO_CALL_MEMBER(OpenSHC::Map::WildlifeState_Func::updateSection1034Info, (&DAT_WildlifeState))();
            MACRO_CALL_MEMBER(OpenSHC::Map::WildlifeState_Func::updateNofFpoints, (&DAT_WildlifeState))();
            MACRO_CALL_MEMBER(
                OpenSHC::UI::MinimapViewState_Func::setTileColorsDependingOnMapSize, (&DAT_MinimapViewState))(0, 100);
            MACRO_CALL_MEMBER(OpenSHC::UI::MinimapViewState_Func::setMapPropertyDependingOnMapSize,
                (&DAT_MinimapViewState))(0, 100);
            MACRO_CALL_MEMBER(OpenSHC::Rendering::ViewportRenderState_Func::setViewportBasedOnMapSize,
                (&DAT_ViewportRenderState))();
            DAT_GameCore.descriptionUseStringTable = FALSE;
            DAT_GameCore.U3_mapLockedState = OpenSHC::Map::MLS_EDITABLE;
            DAT_GameCore.temporaryTextBufferOfSize1000[0] = '\0';
            // both arms the same; the original still compares (one call: quick_diff 0.9704 -> 0.7636)
            if (DAT_GameCore.U2_mapType_singleOrMulti == 1) {
                MACRO_CALL_MEMBER(OpenSHC::Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                    OpenSHC::UI::Enums::MVT_MAP_EDITOR_PROPERTIES, 0);
            } else {
                MACRO_CALL_MEMBER(OpenSHC::Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                    OpenSHC::UI::Enums::MVT_MAP_EDITOR_PROPERTIES, 0);
            }
            DAT_GameCore.mapLoadedForEditor = TRUE;
        }

    }
}
}
