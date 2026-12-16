#pragma warning(disable : 4996)

#include "../TileMapState.func.hpp"

#include "OpenSHC/AI/AIVState.func.hpp"
#include "OpenSHC/Game/GameStateStructures.func.hpp"
#include "OpenSHC/IO/LowLevelMemory.func.hpp"
#include "OpenSHC/Map.func.hpp"
#include "OpenSHC/Map/Buildings/BuildingsState.func.hpp"
#include "OpenSHC/Map/Entities/EntityState.func.hpp"
#include "OpenSHC/Map/LandscapeState.func.hpp"
#include "OpenSHC/Map/MapPropertiesState.func.hpp"
#include "OpenSHC/Map/Navigation/PathFindingState.func.hpp"
#include "OpenSHC/Map/Units/TribesState.func.hpp"
#include "OpenSHC/Map/Units/TroopValueState.func.hpp"
#include "OpenSHC/Map/Units/UnitsState.func.hpp"
#include "OpenSHC/Map/WildlifeState.func.hpp"
#include "OpenSHC/Rendering/ViewportRenderState.func.hpp"
#include "OpenSHC/Text/UserTextHandler.func.hpp"
#include "OpenSHC/UI/HoveredState.func.hpp"
#include "OpenSHC/UI/MinimapViewState.func.hpp"
#include "OpenSHC/Game/GameMode.hpp"
#include "OpenSHC/Game/GameMode2.hpp"
#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"

#include "OpenSHC/Globals/DAT_AIVState.hpp"
#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_EntityState.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_HoveredState.hpp"
#include "OpenSHC/Globals/DAT_LandscapeState.hpp"
#include "OpenSHC/Globals/DAT_LowLevelMemory.hpp"
#include "OpenSHC/Globals/DAT_MapPropertiesState.hpp"
#include "OpenSHC/Globals/DAT_MinimapViewState.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_TribesState.hpp"
#include "OpenSHC/Globals/DAT_TroopValueState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/DAT_UserTextHandlerState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"
#include "OpenSHC/Globals/DAT_WallAndPitchState.hpp"
#include "OpenSHC/Globals/DAT_WildlifeState.hpp"
#include "OpenSHC/Globals/FilePackagerObj.hpp"

namespace OpenSHC {
namespace Map {

    using OpenSHC::Game::GameMode;
    using OpenSHC::Game::GameMode2;

    // FUNCTION: STRONGHOLDCRUSADER 0x00512450
    void TileMapState::prepareMap()
    {
        int savedX = DAT_ViewportRenderState.viewportState.viewportX;
        int savedY = DAT_ViewportRenderState.viewportState.viewportY;
        if (DAT_GameSynchronyState.currentGameModeCopy_SEC_Section1106
            == OpenSHC::Game::GM_SKIRMISH_SINGLE_PLAYER) {
            DAT_GameSynchronyState.currentGameMode = OpenSHC::Game::GM_SKIRMISH_SINGLE_PLAYER;
            DAT_GameSynchronyState.isHost = TRUE;
            char* name = MACRO_CALL_MEMBER(
                OpenSHC::Text::UserTextHandler_Func::getTextArrayPointer, (&DAT_UserTextHandlerState))(0);
            strcpy(DAT_GameSynchronyState.DAT_PlayerNames[1], name);
            MACRO_CALL_MEMBER(OpenSHC::AI::AIVState_Func::syncAIPlayerNamesAndBuildIntervals, (&DAT_AIVState))();
            DAT_GameSynchronyState.currentPlayerSlotID = 1;
        } else if (DAT_GameCore.gameMode_2 == OpenSHC::Game::GM_CAMPAIGN_MISSION) {
            if (DAT_GameCore.missionNumber1to20 < 16) {
                DAT_GameSynchronyState.currentGameMode = OpenSHC::Game::GM_SOLITARY;
            }
        } else if (DAT_GameCore.gameMode_2 == OpenSHC::Game::GM_BUILDERUnk) {
            DAT_GameSynchronyState.currentGameMode = OpenSHC::Game::GM_SOLITARY;
        }

        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::changeMapOrientation, this)(
            (MapOrientation)this->mapOrientation);
        DAT_PathFindingState.searchGeneration = 1;
        MACRO_CALL_MEMBER(OpenSHC::IO::LowLevelMemory_Func::fillMemory_ByteValue, (&DAT_LowLevelMemory))(
            sizeof(DAT_TileMapState.WalkLayer), 0, DAT_TileMapState.WalkLayer);
        DAT_ViewportRenderState.viewportState.viewportX = savedX;
        DAT_ViewportRenderState.viewportState.viewportY = savedY;
        MACRO_CALL_MEMBER(
            OpenSHC::Rendering::ViewportRenderState_Func::setViewportBasedOnMapSize, (&DAT_ViewportRenderState))();
        MACRO_CALL_MEMBER(OpenSHC::Rendering::ViewportRenderState_Func::setTileSystemMemoryLookupArrays,
            (&DAT_ViewportRenderState))();
        MACRO_CALL_MEMBER(OpenSHC::Rendering::ViewportRenderState_Func::tweakValidTilesToExcludeMapBorders,
            (&DAT_ViewportRenderState))();
        DAT_BuildingsState.maxBuildingsCount = 2000;
        DAT_UnitsState.maxUnitCount = 2500;
        DAT_PathFindingState.maxClimbDataCount = 200;
        DAT_EntityState.maxEntityCount = 3000;
        this->currentMoatCount = 16000;
        DAT_LandscapeState.maxTreeCount = 2000;
        this->maxPitchDitchCount = 4000;
        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::resetHeightAndMapBorders, this)(this->mapSize);
        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::toggleFlatView, this)(0);
        DAT_TileMapState.field_0x5548d0 = 0;
        DAT_TileMapState.flatViewToggleValue2 = 0;
        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::setChangedLayerToThreeAndMapping0x40x40, this)();
        this->forceUpdateLogicalAndMiscDisplayLayers = 1;
        this->forceUpdateTextureTilemap = 1;
        this->forceUpdateGFXLayers = 1;
        this->forceUpdateMacroLayerFlag = 1;
        this->field_0x55487c = 500;

        MACRO_CALL_MEMBER(OpenSHC::Map::Units::TribesState_Func::upgradeTribeArrayLayoutForMapVersion,
            (&DAT_TribesState))((PackagedFileMagicNum)FilePackagerObj.versionNumOfCurrentFileTypeUnk,
            (PackagedFileMagicNum)FilePackagerObj.packagerMapVersionNumUnk);
        MACRO_CALL_MEMBER(OpenSHC::Map::Units::TroopValueState_Func::uselessFunction, (&DAT_TroopValueState))(
            (PackagedFileMagicNum)FilePackagerObj.versionNumOfCurrentFileTypeUnk,
            (PackagedFileMagicNum)FilePackagerObj.packagerMapVersionNumUnk);
        MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::upgradeMapFormatForUnits, (&DAT_UnitsState))(
            (PackagedFileMagicNum)FilePackagerObj.versionNumOfCurrentFileTypeUnk,
            (PackagedFileMagicNum)FilePackagerObj.packagerMapVersionNumUnk);
        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::upgradeMapFormatLogicLayer, (&DAT_TileMapState))(
            (PackagedFileMagicNum)FilePackagerObj.versionNumOfCurrentFileTypeUnk,
            (PackagedFileMagicNum)FilePackagerObj.packagerMapVersionNumUnk);
        MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::upgradeBuildingsForMapVersion,
            (&DAT_BuildingsState))(FilePackagerObj.versionNumOfCurrentFileTypeUnk,
            (PackagedFileMagicNum)FilePackagerObj.packagerMapVersionNumUnk);
        MACRO_CALL_MEMBER(OpenSHC::Map::LandscapeState_Func::upgradeTreesAndRocksForMapVersion,
            (&DAT_LandscapeState))((PackagedFileMagicNum)FilePackagerObj.versionNumOfCurrentFileTypeUnk,
            (PackagedFileMagicNum)FilePackagerObj.packagerMapVersionNumUnk);
        MACRO_CALL_MEMBER(OpenSHC::Map::Units::TribesState_Func::upgradeMapTribesState, (&DAT_TribesState))(
            (PackagedFileMagicNum)FilePackagerObj.versionNumOfCurrentFileTypeUnk,
            (PackagedFileMagicNum)FilePackagerObj.packagerMapVersionNumUnk);
        MACRO_CALL_MEMBER(OpenSHC::Game::GameStateStructures_Func::migrateGameStateForMapVersion, (&DAT_GameState))(
            (PackagedFileMagicNum)FilePackagerObj.versionNumOfCurrentFileTypeUnk,
            (PackagedFileMagicNum)FilePackagerObj.packagerMapVersionNumUnk);
        MACRO_CALL_MEMBER(OpenSHC::Map::Entities::EntityState_Func::handleMapVersionUpgrade, (&DAT_EntityState))(
            (PackagedFileMagicNum)FilePackagerObj.versionNumOfCurrentFileTypeUnk,
            (PackagedFileMagicNum)FilePackagerObj.packagerMapVersionNumUnk);
        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::recountTotalOwnedMoats, this)();
        MACRO_CALL_MEMBER(
            OpenSHC::Map::Navigation::PathFindingState_Func::updatePathLinkageLayerForEachBuildingAtEachTile,
            (&DAT_PathFindingState))();
        MACRO_CALL_MEMBER(
            OpenSHC::Map::Navigation::PathFindingState_Func::updateSeparateAreaTileMap, (&DAT_PathFindingState))(1);
        MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::updatePathLinkageLayerForAllBuildings,
            (&DAT_BuildingsState))();
        MACRO_CALL_MEMBER(
            OpenSHC::Map::Navigation::PathFindingState_Func::updateClimbData, (&DAT_PathFindingState))();
        MACRO_CALL_MEMBER(
            OpenSHC::Map::Buildings::BuildingsState_Func::clearBuildingValueWhenStateIsTwo, (&DAT_BuildingsState))();
        MACRO_CALL_MEMBER(OpenSHC::Map::LandscapeState_Func::setCurrentTimeOnSomeTrees, (&DAT_LandscapeState))();
        MACRO_CALL_MEMBER(OpenSHC::Map::LandscapeState_Func::resetWind, (&DAT_LandscapeState))();
        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::collectCliffEdgeTilesForClimbData, this)();
        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::clearInvalidMoatEntries, this)();
        MACRO_CALL_MEMBER(
            OpenSHC::Game::GameStateStructures_Func::initializeGameStateAfterMapLoad, (&DAT_GameState))();
        MACRO_CALL_MEMBER(OpenSHC::Map::MapPropertiesState_Func::sortEventsByDate, (&DAT_MapPropertiesState))();
        MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::applyVersionUpgradeAccessibilityRecompute,
            (&DAT_BuildingsState))((PackagedFileMagicNum)FilePackagerObj.versionNumOfCurrentFileTypeUnk,
            (PackagedFileMagicNum)FilePackagerObj.packagerMapVersionNumUnk);
        MACRO_CALL_MEMBER(
            OpenSHC::Map::Navigation::PathFindingState_Func::updateSeparateAreaTileMap, (&DAT_PathFindingState))(1);
        MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::updatePathLinkageLayerForAllBuildings,
            (&DAT_BuildingsState))();

        for (int row = 0; row < countof(DAT_WildlifeState.grid); row++) {
            MACRO_CALL_MEMBER(OpenSHC::Map::WildlifeState_Func::updateWildlifeGrid, (&DAT_WildlifeState))(row);
        }
        MACRO_CALL_MEMBER(OpenSHC::Map::WildlifeState_Func::updateWildlife, (&DAT_WildlifeState))();
        MACRO_CALL_MEMBER(OpenSHC::Map::WildlifeState_Func::updateSection1034Info, (&DAT_WildlifeState))();
        MACRO_CALL_MEMBER(OpenSHC::Map::WildlifeState_Func::updateNofFpoints, (&DAT_WildlifeState))();
        MACRO_CALL(OpenSHC::Map_Func::ResetSomeValuesFunctionUnk)();
        DAT_WallAndPitchState.countdown = 0;
        MACRO_CALL_MEMBER(OpenSHC::UI::HoveredState_Func::clearHoveredState, (&DAT_HoveredState))();
        DAT_GameCore.gamePausedLogical = 0xffffffff;
        MACRO_CALL_MEMBER(OpenSHC::Game::GameStateStructures_Func::processGameTick, (&DAT_GameState))();
        MACRO_CALL_MEMBER(
            OpenSHC::Map::Navigation::PathFindingState_Func::updateSeparateAreaTileMap, (&DAT_PathFindingState))(1);
        MACRO_CALL_MEMBER(
            OpenSHC::UI::MinimapViewState_Func::setTileColorsDependingOnMapSize, (&DAT_MinimapViewState))(0, 100);
        MACRO_CALL_MEMBER(
            OpenSHC::UI::MinimapViewState_Func::setMapPropertyDependingOnMapSize, (&DAT_MinimapViewState))(0, 100);
    }

}
}
