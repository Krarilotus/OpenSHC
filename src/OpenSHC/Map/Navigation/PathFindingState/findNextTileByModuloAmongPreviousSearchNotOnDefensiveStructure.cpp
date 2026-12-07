#include "../PathFindingState.func.hpp"

#include "OpenSHC/Map/LogicHelpers/Logic1.hpp"

#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_TribesState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

namespace OpenSHC {
namespace Map {
    namespace Navigation {

        using OpenSHC::Map::LogicHelpers::L_KEEP_NON_MANOR_HOUSE;
        using OpenSHC::Map::LogicHelpers::L_WALL_OR_GATEHOUSE;

        /*
          Continues the results of the last search where the previous call stopped, while they belong to the same
          search: the next reached tile that is not part of a wall, gatehouse or keep and whose Manhattan distance to
          (x, y) is a multiple of modulo. Returns it (and sets the ALG_Result fields), or 0.
         */
        // FUNCTION: STRONGHOLDCRUSADER 0x00497180
        dword PathFindingState::findNextTileByModuloAmongPreviousSearchNotOnDefensiveStructure(int modulo, int x, int y)
        {
            int const generation = DAT_TileMapState::instance.WalkLayer[this->searchQueue.tilesQueue[0]];
            int index = DAT_TribesState::instance.ALG_ResultTileIndex;
            while (true) {
                int const tile = this->searchQueue.tilesQueue[index];
                int const tileY = DAT_ViewportRenderState::instance.tileTranslationMatrix_YComponent[tile];
                int const distance = DAT_TileMapState::instance.CertainPathLayer[tile];
                if ((DAT_TileMapState::instance.LogicLayer[tile] & (L_WALL_OR_GATEHOUSE | L_KEEP_NON_MANOR_HOUSE)) == 0
                    && distance > 0) {
                    int const distanceX
                        = abs(tile - DAT_ViewportRenderState::instance.translationMatrix[tileY].addXgetTile - x);
                    if ((distanceX + abs(tileY - y)) % modulo == 0 && distance < 4000) {
                        break;
                    }
                }
                index++;
                if (index > 4000 || DAT_TileMapState::instance.WalkLayer[tile] != generation) {
                    return 0;
                }
            }
            dword const result = this->searchQueue.tilesQueue[index];
            DAT_TribesState::instance.ALG_ResultY = this->searchQueue.yQueue[index];
            DAT_TribesState::instance.ALG_ResultTileIndex = index;
            DAT_TribesState::instance.ALG_ResultX = result
                - DAT_ViewportRenderState::instance.translationMatrix[DAT_TribesState::instance.ALG_ResultY]
                      .addXgetTile;
            return result;
        }

    }
}
}
