#include "../BuildingsState.func.hpp"

#include "OpenSHC/Map/Buildings/BuildingLogicalState.hpp"
#include "OpenSHC/Map/Buildings/BuildingType.hpp"

#include "core/Fixes.hpp"

namespace OpenSHC {
namespace Map {
    namespace Buildings {

        // FUNCTION: STRONGHOLDCRUSADER 0x0040AA10
        int BuildingsState::countFarms(int playerID, BOOLEnum excludeAIVPlaced)
        {
            int count = 0;
            for (int buildingID = 1; buildingID < this->maxBuildingsCount; ++buildingID) {
                if (this->buildings[buildingID].logicalState == BLS_NORMAL
                    && this->buildings[buildingID].owner == playerID
                    && (this->buildings[buildingID].buildingType == BT_WHEATFARM
                        || this->buildings[buildingID].buildingType == BT_APPLEFARM
                        || this->buildings[buildingID].buildingType == BT_DAIRYFARM
#if OPENSHC_FIXES
                        // Fix (hopfarm-limit-fix/hopfarm_limit_fix): hop farms are left out of the count, so the AI
                        // can build them past the farm limit of its AIV -> count hop farms like the other farms.
                        || (OPENSHC_FIX_ACTIVE(HOPFARM_LIMIT) && this->buildings[buildingID].buildingType == BT_HOPFARM)
#endif
                            )
                    && (!excludeAIVPlaced || this->buildings[buildingID].field_0x2c8 == 0)) {
                    ++count;
                }
            }
            return count;
        }

    }
}
}
