#include "../LandscapeState.func.hpp"

#include "OpenSHC/Map/Navigation/PathFindingState.func.hpp"
#include "OpenSHC/Map/TileMapState.func.hpp"
#include "OpenSHC/Map/LogicHelpers/Logic1.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_LandscapeState.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"

namespace OpenSHC {
namespace Map {

    // FUNCTION: STRONGHOLDCRUSADER 0x004F3560
    void LandscapeState::placeAppleTree(int buildingID, undefined4 treeX, undefined4 treeY)
    {
        int const treeID = MACRO_CALL_MEMBER(LandscapeState_Func::createTree, (&DAT_LandscapeState))(
            treeX, treeY, Trees::TT_TREE_APPLE, 1, 0, 0, 0);
        if (treeID == 0) {
            return;
        }
        DAT_LandscapeState.trees[treeID].appleFarmID = (short)buildingID;
        DAT_LandscapeState.trees[treeID].appleFarmUID
            = DAT_BuildingsState.buildings[buildingID].uid;
        DAT_LandscapeState.trees[treeID].stageTracker
            = DAT_LandscapeState.trees[treeID].rng1 & 0x1f;
        DAT_TileMapState.LogicLayer[DAT_LandscapeState.trees[treeID].tile] |= LogicHelpers::L_TREE;
        DAT_TileMapState.OrganismLayer[DAT_LandscapeState.trees[treeID].tile] = (short)treeID;
        MACRO_CALL_MEMBER(TileMapState_Func::applyTreeBrushToLogicalLayer, (&DAT_TileMapState))(treeID, 0);
        MACRO_CALL_MEMBER(
            Navigation::PathFindingState_Func::updatePathLinkagesInAllEightDirections, (&DAT_PathFindingState))(
            DAT_LandscapeState.trees[treeID].yPosition, DAT_LandscapeState.trees[treeID].tile);
        DAT_PathFindingState.toggleUpdateSeparateAreaTileMap = 1;
    }

}
}
