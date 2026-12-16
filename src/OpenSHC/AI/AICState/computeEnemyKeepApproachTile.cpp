#include "../AICState.func.hpp"

#include "OpenSHC/IO/LowLevelMemory.func.hpp"
#include "OpenSHC/Map/LandscapeState.func.hpp"
#include "OpenSHC/Map/Navigation/DirectionAlgorithmState.func.hpp"
#include "OpenSHC/Map/Navigation/PathFindingState.func.hpp"
#include "OpenSHC/Game/Player/Enums/BuildingEntryInfoEnum.hpp"
#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"

#include "OpenSHC/Globals/DAT_DirectionAlgorithmState.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_LandscapeState.hpp"
#include "OpenSHC/Globals/DAT_LowLevelMemory.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

namespace OpenSHC {
namespace AI {

    // FUNCTION: STRONGHOLDCRUSADER 0x004CE200
    void AICState::computeEnemyKeepApproachTile(int playerID)
    {
        int keepX = DAT_GameState.playerDataArray[playerID]
                        .buildingEntryInfos[OpenSHC::Game::Player::Enums::BEIE_CAMPGROUND]
                        .xEntry;
        int keepY = DAT_GameState.playerDataArray[playerID]
                        .buildingEntryInfos[OpenSHC::Game::Player::Enums::BEIE_CAMPGROUND]
                        .yEntry;
        this->aiBorderTilesIndex = 0;
        MACRO_CALL_MEMBER(OpenSHC::IO::LowLevelMemory_Func::fillMemory_ByteValue, (&DAT_LowLevelMemory))(
            sizeof(this->aiBorderTiles), 0, this->aiBorderTiles);
        MACRO_CALL_MEMBER(OpenSHC::AI::AICState_Func::recomputeAIPathCostToAttackedKeep, this)(playerID, 1);

        for (int i = 0; i < this->aiBorderTilesIndex; i++) {
            int tile = this->aiBorderTiles[i].tile;
            MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::DirectionAlgorithmState_Func::setAxisBasedDistanceResult,
                (&DAT_DirectionAlgorithmState))(keepX, keepY,
                tile
                    - DAT_ViewportRenderState
                        .translationMatrix[DAT_ViewportRenderState.tileTranslationMatrix_YComponent[tile]]
                        .addXgetTile,
                DAT_ViewportRenderState.tileTranslationMatrix_YComponent[tile]);
            this->aiBorderTiles[i].distance = DAT_TileMapState.unitDeathHeatMap[tile]
                + DAT_DirectionAlgorithmState.distanceHigh;
        }

        int shortestDistanceTile = 0;
        int shortestDistance = 100000;
        for (int i = 0; i < this->aiBorderTilesIndex; i++) {
            int distance = this->aiBorderTiles[i].distance;
            if (distance < shortestDistance) {
                shortestDistanceTile = this->aiBorderTiles[i].tile;
                shortestDistance = distance;
            }
        }

        DAT_GameState.playerDataArray[playerID].shortestDistanceTile = 0;
        if (shortestDistanceTile <= 0)
            return;

        int y = DAT_ViewportRenderState.tileTranslationMatrix_YComponent[shortestDistanceTile];
        DAT_GameState.playerDataArray[playerID].shortestDistanceY = y;
        DAT_GameState.playerDataArray[playerID].shortestDistanceTile = shortestDistanceTile;
        int x = shortestDistanceTile - DAT_ViewportRenderState.translationMatrix[y].addXgetTile;
        DAT_GameState.playerDataArray[playerID].shortestDistanceX = x;
        DAT_GameState.mapAndTime.signpostEntryData[playerID - 1].x = x;
        DAT_GameState.mapAndTime.signpostEntryData[playerID - 1].y
            = DAT_GameState.playerDataArray[playerID].shortestDistanceY;

        int treeID = DAT_TileMapState.OrganismLayer
                         [DAT_ViewportRenderState
                                 .translationMatrix[DAT_GameState.playerDataArray[playerID].shortestDistanceY]
                                 .addXgetTile
                             + DAT_GameState.playerDataArray[playerID].shortestDistanceX];
        if (treeID != 0)
            MACRO_CALL_MEMBER(OpenSHC::Map::LandscapeState_Func::removeTree, (&DAT_LandscapeState))(treeID);
        MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::findLinkageBasedPathOrWalkRadius,
            (&DAT_PathFindingState))(DAT_GameState.mapAndTime.signpostEntryData[playerID - 1].x,
            DAT_GameState.mapAndTime.signpostEntryData[playerID - 1].y, -1, -1, 2000, FALSE);
        MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::storeDestinationOptionsUnk,
            (&DAT_PathFindingState))(playerID - 1);
    }

}
}
