#include "../Helpers.func.hpp"

#include "OpenSHC/Game/GameStateStructures.func.hpp"
#include "OpenSHC/Map/Buildings/BuildingsState.func.hpp"
#include "OpenSHC/Map/MapPropertiesState.func.hpp"
#include "OpenSHC/Map/Navigation/PathFindingState.func.hpp"
#include "OpenSHC/Map/TileMapState.func.hpp"
#include "OpenSHC/Map/Units/TribesState.func.hpp"
#include "OpenSHC/Rendering/ViewportRenderState.func.hpp"
#include "OpenSHC/UI/Drawing/TextureRenderCore.func.hpp"
#include "OpenSHC/UI/MinimapViewState.func.hpp"
#include "OpenSHC/string-literals.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_MapPropertiesState.hpp"
#include "OpenSHC/Globals/DAT_MinimapViewState.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_TextureRenderCoreObject.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_TribesState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

namespace OpenSHC {
namespace UI {

    // FUNCTION: STRONGHOLDCRUSADER 0x0042F010
    void Helpers::InitializeBasicMap()
    {
        DAT_GameCore.currentlyInGameUnk_0xa4 = FALSE;
        DAT_TextureRenderCoreObject.totalLoadedGfx = 0;
        // "frontend_builder2.tgx"
        MACRO_CALL_MEMBER(UI::Drawing::TextureRenderCore_Func::loadGfxFile, (&DAT_TextureRenderCoreObject))(
            s_frontend_builder2_tgx_005a206c);
        MACRO_CALL_MEMBER(Game::GameStateStructures_Func::clearMapAndTimeAndPlayerData, (&DAT_GameState))();
        MACRO_CALL_MEMBER(Game::GameStateStructures_Func::clearSignpostData, (&DAT_GameState))();
        MACRO_CALL_MEMBER(Map::TileMapState_Func::setupAllMapSections, (&DAT_TileMapState))();
        MACRO_CALL_MEMBER(Map::TileMapState_Func::resetHeightAndMapBorders, (&DAT_TileMapState))(
            DAT_TileMapState.mapSize);
        DAT_PathFindingState.toggleUpdateSeparateAreaTileMap = 1;
        MACRO_CALL_MEMBER(Map::Navigation::PathFindingState_Func::updatePathLinkageLayerForEachBuildingAtEachTile,
            (&DAT_PathFindingState))();
        MACRO_CALL_MEMBER(Map::Navigation::PathFindingState_Func::updateSeparateAreaTileMap, (&DAT_PathFindingState))(
            1);
        MACRO_CALL_MEMBER(
            Map::Buildings::BuildingsState_Func::updatePathLinkageLayerForAllBuildings, (&DAT_BuildingsState))();
        MACRO_CALL_MEMBER(Map::TileMapState_Func::forceFullTileMapRedraw, (&DAT_TileMapState))();
        MACRO_CALL_MEMBER(UI::MinimapViewState_Func::setTileColorsDependingOnMapSize, (&DAT_MinimapViewState))(
            0, 100);
        MACRO_CALL_MEMBER(UI::MinimapViewState_Func::setMapPropertyDependingOnMapSize, (&DAT_MinimapViewState))(
            0, 100);
        DAT_GameState.mapAndTime.editScenarioExtraOptions = 0;
        MACRO_CALL_MEMBER(
            OpenSHC::Rendering::ViewportRenderState_Func::setViewportBasedOnMapSize, (&DAT_ViewportRenderState))();
        DAT_GameCore.descriptionUseStringTable = 0;
        DAT_GameCore.temporaryTextBufferOfSize1000[0] = '\0';
        DAT_TileMapState.unitPlacementCount = 1;
        MACRO_CALL_MEMBER(
            Map::MapPropertiesState_Func::setStartingYearAndStartingResources, (&DAT_MapPropertiesState))();
        MACRO_CALL_MEMBER(Map::Units::TribesState_Func::clearAnimalSpawnLocationsUnk, (&DAT_TribesState))();
        DAT_GameCore.mapU4Int3_balanced = 0;
        for (int i = 0; i < 7; ++i) {
            DAT_MapPropertiesState.barracksRecruitability.array.barracksRecruitability[i] = 1;
            DAT_MapPropertiesState.SEC_MercRecruitable[i] = 1;
        }
        DAT_MapPropertiesState.SEC_XbowProducible_save = 1;
        DAT_MapPropertiesState.SEC_BowProducible_save = 1;
        DAT_MapPropertiesState.SEC_PikeProducible_save = 1;
        DAT_MapPropertiesState.SEC_SpearProducible_save = 1;
        DAT_MapPropertiesState.SEC_SwordProducible_save = 1;
        DAT_MapPropertiesState.SEC_MaceProducible_save = 1;
        DAT_GameCore.mapU4Int1 = 0;
        MACRO_CALL(UI::Helpers_Func::LoadTGX_shc_back)();
    }

}
}
