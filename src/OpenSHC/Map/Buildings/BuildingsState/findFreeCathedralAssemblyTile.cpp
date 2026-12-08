#include "../BuildingsState.func.hpp"

#include "OpenSHC/Map/Navigation/PathFindingState.func.hpp"

#include "OpenSHC/Globals/DAT_BuildingDefinedData.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

#include "core/Fixes.hpp"

namespace OpenSHC {
namespace Map {
    namespace Buildings {

        // FUNCTION: STRONGHOLDCRUSADER 0x0040E610
        BOOLEnum BuildingsState::findFreeCathedralAssemblyTile(int playerID, int unitID)
        {
            if (DAT_GameState::instance.playerDataArray[playerID].specialBuildingAssemblyPoints[3].x != 0) {
                int const assemblyX
                    = DAT_GameState::instance.playerDataArray[playerID].specialBuildingAssemblyPoints[3].x;
                int const assemblyY
                    = DAT_GameState::instance.playerDataArray[playerID].specialBuildingAssemblyPoints[3].y;
                for (int i = (short)DAT_GameState::instance.playerDataArray[playerID].someCount30; i < 49; ++i) {
                    // The original reads the fixed offset [3] on every iteration instead of offset [i].
                    int offset = 3;
#if OPENSHC_FIXES
                    if (OPENSHC_FIX_ACTIVE(MONKS_RALLY)) {
                        // Fix (smarter-recruits/rally-monks-fix): the same tile is tried 49 times, and when it is
                        // taken the monk walks to the cathedral's door -> try the tiles around the rally point.
                        offset = i;
                    }
#endif
                    int const x = DAT_BuildingDefinedData::instance.SearchRelatedXYOffsets_1[offset].x + assemblyX;
                    int const y = DAT_BuildingDefinedData::instance.SearchRelatedXYOffsets_1[offset].y + assemblyY;
                    int const tile = DAT_ViewportRenderState::instance.translationMatrix[y].addXgetTile + x;
                    int const occupantID = DAT_TileMapState::instance.UnitLayer[tile];
                    if (occupantID != 0 && occupantID != unitID
                        && DAT_UnitsState::instance.units[unitID].movementRelated == 8) {
                        continue;
                    }
                    if (MACRO_CALL_MEMBER(
                            Navigation::PathFindingState_Func::calculateCanPlayerUnitsNavigateToAreaFromArea,
                            DAT_PathFindingState::ptr)(playerID,
                            DAT_TileMapState::instance.PathConnectionLayer[DAT_UnitsState::instance.units[unitID].tile],
                            DAT_TileMapState::instance.PathConnectionLayer[tile], 0)
                        != 0) {
                        this->DAT_TempXOffset = x;
                        this->DAT_TempYOffset = y;
                        if (x == DAT_UnitsState::instance.units[unitID].x
                            && y == DAT_UnitsState::instance.units[unitID].y) {
                            return FALSE;
                        }
                        return TRUE;
                    }
                }
                return FALSE;
            }
            return FALSE;
        }

    }
}
}
