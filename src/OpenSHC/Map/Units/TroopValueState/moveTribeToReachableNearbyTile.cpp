#include "../TroopValueState.func.hpp"

#include "OpenSHC/Map.func.hpp"
#include "OpenSHC/Map/Buildings/BuildingsState.func.hpp"
#include "OpenSHC/Map/Navigation/PathFindingState.func.hpp"
#include "OpenSHC/Map/Units/TribesState.func.hpp"
#include "OpenSHC/Map/Units/Instructions/UnitMatchSpeedEnum.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_TribesState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

namespace OpenSHC {
namespace Map {
    namespace Units {

        // FUNCTION: STRONGHOLDCRUSADER 0x0051D1C0
        void TroopValueState::moveTribeToReachableNearbyTile(int tribeID)
        {
            int const unitID = DAT_TribesState.tribes[tribeID].selectionTargetUnitID;
            MACRO_CALL_MEMBER(Map::Buildings::BuildingsState_Func::updatePathLinkageTileMap, (&DAT_BuildingsState))(
                1);
            int tile = MACRO_CALL_MEMBER(Map::Navigation::PathFindingState_Func::pathfindingRelated49ff20,
                (&DAT_PathFindingState))(DAT_UnitsState.units[unitID].x,
                DAT_UnitsState.units[unitID].y, DAT_UnitsState.units[unitID].owner, 12, 0);
            if (tile <= 0) {
                tile = MACRO_CALL_MEMBER(Map::Navigation::PathFindingState_Func::pathfindingRelated49ff20,
                    (&DAT_PathFindingState))(DAT_UnitsState.units[unitID].x,
                    DAT_UnitsState.units[unitID].y, DAT_UnitsState.units[unitID].owner, 30, 0);
                if (tile <= 0) {
                    tile = MACRO_CALL_MEMBER(Map::Navigation::PathFindingState_Func::pathfindingRelated49ff20,
                        (&DAT_PathFindingState))(DAT_UnitsState.units[unitID].x,
                        DAT_UnitsState.units[unitID].y, DAT_UnitsState.units[unitID].owner, 50, 0);
                }
            }
            MACRO_CALL_MEMBER(Map::Buildings::BuildingsState_Func::updatePathLinkageTileMap, (&DAT_BuildingsState))(
                0);
            if (0 < tile) {
                MACRO_CALL_MEMBER(Map::Units::TribesState_Func::giveTribeMoveInstruction, (&DAT_TribesState))(tribeID,
                    tile
                        - DAT_ViewportRenderState
                            .translationMatrix[DAT_ViewportRenderState.tileTranslationMatrix_YComponent[tile]]
                            .addXgetTile,
                    DAT_ViewportRenderState.tileTranslationMatrix_YComponent[tile], 0, 0,
                    Map::Units::Instructions::UMSE_0);
            }
        }

    }
}
}
