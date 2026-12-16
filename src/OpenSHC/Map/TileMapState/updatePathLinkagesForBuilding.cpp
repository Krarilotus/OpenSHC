#include "../TileMapState.func.hpp"

#include "OpenSHC/Map/Navigation/PathFindingState.func.hpp"
#include "OpenSHC/Map/Buildings/BuildingType.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

namespace OpenSHC {
namespace Map {

    // FUNCTION: STRONGHOLDCRUSADER 0x00506AD0
    void TileMapState::updatePathLinkagesForBuilding(int buildingID)
    {
        int buildingSizeTileIndex = 0;

        do {
            MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::getBuildingSizeIndexMappingData, this)(
                buildingSizeTileIndex, DAT_BuildingsState.buildings[buildingID].widthOrHeight);
            int tileUnk = DAT_ViewportRenderState
                              .translationMatrix[DAT_BuildingsState.buildings[buildingID].y + this->buildingY]
                              .addXgetTile
                + DAT_BuildingsState.buildings[buildingID].x + this->buildingX;
            MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::updatePathLinkagesInAllEightDirections,
                (&DAT_PathFindingState))(
                DAT_BuildingsState.buildings[buildingID].y + this->buildingY, tileUnk);
            MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::clearMoat, this)(tileUnk);
            buildingSizeTileIndex++;
        } while (buildingSizeTileIndex < this->constructionTileCount);

        short buildingType = DAT_BuildingsState.buildings[buildingID].buildingType;
        if (buildingType == OpenSHC::Map::Buildings::BT_GATEHOUSELARGE) {
            MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::updatePathLinkageTileMapRelatedToGates,
                (&DAT_PathFindingState))(buildingID);
            return;
        }
        if (buildingType == OpenSHC::Map::Buildings::BT_GATEHOUSESMALL) {
            MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::updatePathLinkageTileMapRelatedToGates,
                (&DAT_PathFindingState))(buildingID);
            return;
        }
        if (buildingType == OpenSHC::Map::Buildings::BT_WOODGATE1) {
            MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::updatePathLinkageTileMapRelatedToGates,
                (&DAT_PathFindingState))(buildingID);
            return;
        }
        if (buildingType == OpenSHC::Map::Buildings::BT_STONEKEEP) {
            MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::updatePathLinkageTileMapRelatedToKeeps,
                (&DAT_PathFindingState))(buildingID);
            return;
        }
        if (buildingType == OpenSHC::Map::Buildings::BT_STRONGHOLD) {
            MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::updatePathLinkageTileMapRelatedToKeeps,
                (&DAT_PathFindingState))(buildingID);
            return;
        }
        if (buildingType == OpenSHC::Map::Buildings::BT_KEEPFOUR) {
            MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::updatePathLinkageTileMapRelatedToKeeps,
                (&DAT_PathFindingState))(buildingID);
            return;
        }
        if (buildingType == OpenSHC::Map::Buildings::BT_KEEPFIVE) {
            MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::updatePathLinkageTileMapRelatedToKeeps,
                (&DAT_PathFindingState))(buildingID);
            return;
        }
        if (buildingType == OpenSHC::Map::Buildings::BT_SIEGETOWER_PLACED) {
            MACRO_CALL_MEMBER(
                OpenSHC::Map::Navigation::PathFindingState_Func::updatePathLinkageTileMapRelatedToSiegeTower,
                (&DAT_PathFindingState))(buildingID);
        }
    }

}
}
