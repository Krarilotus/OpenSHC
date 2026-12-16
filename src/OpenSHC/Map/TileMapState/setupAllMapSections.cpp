#include "../TileMapState.func.hpp"

#include "OpenSHC/Game/GameStateStructures.func.hpp"
#include "OpenSHC/Global.func.hpp"
#include "OpenSHC/IO/LowLevelMemory.func.hpp"
#include "OpenSHC/Map.func.hpp"
#include "OpenSHC/Map/Buildings/BuildingsState.func.hpp"
#include "OpenSHC/Map/Entities/EntityState.func.hpp"
#include "OpenSHC/Map/LandscapeState.func.hpp"
#include "OpenSHC/Map/Navigation/PathFindingState.func.hpp"
#include "OpenSHC/Map/Units/TribesState.func.hpp"
#include "OpenSHC/Map/Units/UnitsState.func.hpp"
#include "OpenSHC/Rendering/ViewportRenderState.func.hpp"
#include "OpenSHC/UI/MinimapViewState.func.hpp"
#include "OpenSHC/Map/MapConstants.hpp"
#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"

#include "OpenSHC/Globals/DAT_AICState.hpp"
#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_EntityState.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_LandscapeState.hpp"
#include "OpenSHC/Globals/DAT_LowLevelMemory.hpp"
#include "OpenSHC/Globals/DAT_MinimapViewState.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_TribesState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"
#include "OpenSHC/Globals/DAT_WallAndPitchState.hpp"
#include "OpenSHC/Globals/DAT_WindowAndDirectDraw.hpp"
#include "OpenSHC/Globals/GMFirstPictureIndex.hpp"

namespace OpenSHC {
namespace Map {

    using OpenSHC::Map::LogicHelpers::L_BORDER;
    using OpenSHC::Map::LogicHelpers::L_BORDER_EDGE;

    // FUNCTION: STRONGHOLDCRUSADER 0x00512100
    void TileMapState::setupAllMapSections()
    {
        this->temporaryTerrainTypeIndex = 0;
        this->SEC_Section1052 = 0;
        this->SEC_Section1053 = 0;
        this->SEC_Section1054 = 0;
        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::setupTileMapSections, this)();
        DAT_WallAndPitchState.countdown = 0;
        MACRO_CALL_MEMBER(OpenSHC::Rendering::ViewportRenderState_Func::setTileSystemMemoryLookupArrays,
            (&DAT_ViewportRenderState))();
        MACRO_CALL_MEMBER(OpenSHC::Rendering::ViewportRenderState_Func::tweakValidTilesToExcludeMapBorders,
            (&DAT_ViewportRenderState))();
        MACRO_CALL_MEMBER(OpenSHC::Rendering::ViewportRenderState_Func::setupViewport, (&DAT_ViewportRenderState))(
            0, 0, DAT_WindowAndDirectDraw.resolutionX, DAT_WindowAndDirectDraw.resolutionY - 128);
        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::setupLogicalMapBorders, this)();
        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::updateShowHiLayerOrResetChangedLayer, this)();

        for (int tile = 0; tile < countof(this->LogicLayer); tile++) {
            if (this->LogicLayer[tile] == L_BORDER) {
                this->GfxLayer[tile] = GMFirstPictureIndex[2];
            } else if (this->LogicLayer[tile] == L_BORDER_EDGE) {
                this->GfxLayer[tile] = GMFirstPictureIndex[2] + 1;
            } else {
                this->GfxLayer[tile] = GMFirstPictureIndex[2] + 2;
            }
        }

        MACRO_CALL_MEMBER(OpenSHC::IO::LowLevelMemory_Func::fillMemory_ShortValue, (&DAT_LowLevelMemory))(
            MC_MAP_TILES_COUNT, 1, this->PillarGFXLayer);
        MACRO_CALL_MEMBER(OpenSHC::IO::LowLevelMemory_Func::fillMemory_ByteValue, (&DAT_LowLevelMemory))(
            sizeof(this->HeightLayer), 8, this->HeightLayer);
        MACRO_CALL_MEMBER(OpenSHC::IO::LowLevelMemory_Func::fillMemory_ByteValue, (&DAT_LowLevelMemory))(
            sizeof(this->DefaultHeightLayer), 8, this->DefaultHeightLayer);
        DAT_PathFindingState.searchGeneration = 1;
        MACRO_CALL_MEMBER(OpenSHC::IO::LowLevelMemory_Func::fillMemory_ByteValue, (&DAT_LowLevelMemory))(
            sizeof(DAT_TileMapState.WalkLayer), 0, DAT_TileMapState.WalkLayer);
        MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::setChangedLayerZeroBasedOn40x40Layer,
            (&DAT_PathFindingState))(0);
        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::updateLogicalTileMapRelatedSections, this)();
        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::updateGfxLayer, this)();
        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::updateGFXLayers, this)();
        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::resetMoatArray, this)();
        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::resetPitchDitchArray, this)();
        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::toggleFlatView, this)(FALSE);
        DAT_TileMapState.field_0x5548d0 = 0;
        DAT_TileMapState.flatViewToggleValue2 = FALSE;
        MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::clearBuildings, (&DAT_BuildingsState))();
        MACRO_CALL_MEMBER(OpenSHC::Map::LandscapeState_Func::clearRocksAndTrees, (&DAT_LandscapeState))();
        MACRO_CALL_MEMBER(OpenSHC::Map::LandscapeState_Func::resetWind, (&DAT_LandscapeState))();
        ((void(__fastcall*)(OpenSHC::Map::Units::UnitsState*))MACRO_CALL(OpenSHC::Global_Func::DoNothing))(
            (&DAT_UnitsState));
        MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::clearAllUnits, (&DAT_UnitsState))();
        MACRO_CALL_MEMBER(OpenSHC::Map::Units::TribesState_Func::clearAllTribes, (&DAT_TribesState))();
        MACRO_CALL_MEMBER(OpenSHC::Game::GameStateStructures_Func::clearMapAndTimeAndPlayerData, (&DAT_GameState))();
        MACRO_CALL_MEMBER(
            OpenSHC::Game::GameStateStructures_Func::resetVariousCountsAndStatisticsAndStartGoodsAndResources,
            (&DAT_GameState))();
        MACRO_CALL_MEMBER(
            OpenSHC::Game::GameStateStructures_Func::clearCurrentResourcesAndStrongWalls, (&DAT_GameState))();
        MACRO_CALL_MEMBER(
            OpenSHC::Game::GameStateStructures_Func::initializeGameStateAfterMapLoad, (&DAT_GameState))();
        MACRO_CALL_MEMBER(OpenSHC::Game::GameStateStructures_Func::fillWith0xFF, (&DAT_GameState))();
        MACRO_CALL_MEMBER(OpenSHC::Map::Units::TribesState_Func::clearAnimalSpawnLocationsUnk, (&DAT_TribesState))();

        for (int tribe = 0; tribe < countof(DAT_AICState.tribeIDArray); tribe++) {
            DAT_AICState.tribeIDArray[tribe] = 0;
            DAT_AICState.tribeUIDArray[tribe] = 0;
        }
        ((void(__fastcall*)(OpenSHC::Map::Units::UnitsState*))MACRO_CALL(OpenSHC::Global_Func::DoNothing))(
            (&DAT_UnitsState));
        ((void(__fastcall*)(OpenSHC::Map::LandscapeState*))MACRO_CALL(OpenSHC::Global_Func::DoNothing))(
            (&DAT_LandscapeState));
        MACRO_CALL_MEMBER(
            OpenSHC::Map::Entities::EntityState_Func::clearEntityArrayAndSeagullArray, (&DAT_EntityState))();
        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::setChangedLayerToThreeAndMapping0x40x40, this)();
        this->forceUpdateLogicalAndMiscDisplayLayers = TRUE;
        this->forceUpdateTextureTilemap = TRUE;
        this->forceUpdateGFXLayers = TRUE;
        this->forceUpdateMacroLayerFlag = TRUE;
        this->field_0x55487c = 200;
        MACRO_CALL_MEMBER(
            OpenSHC::Map::Navigation::PathFindingState_Func::updatePathLinkageLayerForEachBuildingAtEachTile,
            (&DAT_PathFindingState))();
        MACRO_CALL_MEMBER(
            OpenSHC::Map::Navigation::PathFindingState_Func::updateSeparateAreaTileMap, (&DAT_PathFindingState))(1);
        this->forceUpdateMacroLayerFlag = TRUE;
        this->field_0x55487c = 500;
        MACRO_CALL_MEMBER(
            OpenSHC::UI::MinimapViewState_Func::setTileColorsDependingOnMapSize, (&DAT_MinimapViewState))(0, 100);
        MACRO_CALL_MEMBER(
            OpenSHC::UI::MinimapViewState_Func::setMapPropertyDependingOnMapSize, (&DAT_MinimapViewState))(0, 100);
        DAT_GameCore.currentlyInGameUnk_0xa4 = FALSE;
        MACRO_CALL(OpenSHC::Map_Func::ResetSomeValuesFunctionUnk)();
    }

}
}
