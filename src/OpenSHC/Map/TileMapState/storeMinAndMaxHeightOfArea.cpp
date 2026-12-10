#include "../TileMapState.func.hpp"

#include "OpenSHC/Map/MapConstants.hpp"
#include "OpenSHC/Rendering/ViewportRenderState/xyAreValidInline.hpp"

#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

namespace OpenSHC {
namespace Map {

    // FUNCTION: STRONGHOLDCRUSADER 0x004F9980
    void TileMapState::storeMinAndMaxHeightOfArea(uint x, uint y, int buildingWidthAndHeight)
    {
        this->buildingMinHeight = 1000;
        this->buildingMaxHeight = 0;
        if (!DAT_ViewportRenderState::instance.xyAreValid(x, y)) {
            return;
        }

        int buildingSizeTileIndex = 0;
        do {
            MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::getBuildingSizeIndexMappingData, this)(
                buildingSizeTileIndex, buildingWidthAndHeight);
            uint footprintY = this->buildingY + y;
            uint footprintX = this->buildingX + x;
            if (DAT_ViewportRenderState::instance.xyAreValid(footprintX, footprintY)) {
                int const height
                    = this->HeightLayer[DAT_ViewportRenderState::instance.translationMatrix[footprintY].addXgetTile
                        + this->buildingX + x];
                if (height > this->buildingMaxHeight) {
                    this->buildingMaxHeight = height;
                }
                if (height < this->buildingMinHeight) {
                    this->buildingMinHeight = height;
                }
            }
            buildingSizeTileIndex++;
        } while (buildingSizeTileIndex < this->constructionTileCount);
    }

}
}
