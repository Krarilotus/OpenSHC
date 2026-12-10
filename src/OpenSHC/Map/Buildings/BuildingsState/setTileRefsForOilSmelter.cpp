#include "OpenSHC/Map/Buildings/BuildingsState.func.hpp"
#include "OpenSHC/Map/MapConstants.hpp"
#include "OpenSHC/Rendering/ViewportRenderState/xyAreValidInline.hpp"

#include "OpenSHC/Globals/DAT_BuildingDefinedData.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

namespace OpenSHC {
namespace Map {
    namespace Buildings {

        // FUNCTION: STRONGHOLDCRUSADER 0x0040E740
        void BuildingsState::setTileRefsForOilSmelter(int buildingID)
        {
            for (int i = 0; i < countof(DAT_BuildingDefinedData::instance.field_0xa00c); ++i) {
                uint x = DAT_BuildingDefinedData::instance.field_0xa00c[i].x + (short)this->buildings[buildingID].x;
                uint y = DAT_BuildingDefinedData::instance.field_0xa00c[i].y + (short)this->buildings[buildingID].y;
                if (DAT_ViewportRenderState::instance.xyAreValid(x, y)) {
                    this->buildings[buildingID].tileRefs[i]
                        = DAT_ViewportRenderState::instance.translationMatrix[y].addXgetTile + x;
                }
            }
        }

    }
}
}
