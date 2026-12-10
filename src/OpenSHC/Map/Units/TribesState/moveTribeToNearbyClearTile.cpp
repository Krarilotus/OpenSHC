#include "../TribesState.func.hpp"

#include "OpenSHC/Map/MapConstants.hpp"
#include "OpenSHC/Map/Navigation/Algorithms/XYPair.hpp"
#include "OpenSHC/Map/Units/Instructions/UnitMatchSpeedEnum.hpp"
#include "OpenSHC/Rendering/ViewportRenderState/xyAreValidInline.hpp"

#include "OpenSHC/Globals/DAT_UnitSelectionDefinedData.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

namespace OpenSHC {
namespace Map {
    namespace Units {

        // FUNCTION: STRONGHOLDCRUSADER 0x0052A640
        void TribesState::moveTribeToNearbyClearTile(int tribeID)
        {
            int const _targetUnitID = this->tribes[tribeID].selectionTargetUnitID;
            uint const x0 = DAT_UnitsState::instance.units[_targetUnitID].x;
            uint const y0 = DAT_UnitsState::instance.units[_targetUnitID].y;
            for (int candidate = 0; candidate < countof(DAT_UnitSelectionDefinedData::instance.field_0xcc4);
                ++candidate) {
                uint const x1 = DAT_UnitSelectionDefinedData::instance.field_0xcc4[candidate].x + x0;
                uint const y1 = DAT_UnitSelectionDefinedData::instance.field_0xcc4[candidate].y + y0;
                if (DAT_ViewportRenderState::instance.xyAreValid(x1, y1)
                    && MACRO_CALL_MEMBER(Map::Units::TribesState_Func::isTribePathToDestinationClear, this)(
                           tribeID, x0, y0, x1, y1)
                        != 0) {
                    MACRO_CALL_MEMBER(Map::Units::TribesState_Func::giveTribeMoveInstruction, this)(
                        tribeID, x1, y1, 0, 0, Map::Units::Instructions::UMSE_0);
                    return;
                }
            }
        }

    }
}
}
