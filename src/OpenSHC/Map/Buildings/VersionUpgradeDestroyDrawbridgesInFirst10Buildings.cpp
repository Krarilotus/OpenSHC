#include "../Buildings.func.hpp"

#include "OpenSHC/IO/LowLevelMemory.func.hpp"
#include "OpenSHC/Map/TileMapState.func.hpp"
#include "OpenSHC/Map/Buildings/Building.hpp"
#include "OpenSHC/Map/Buildings/BuildingLogicalState.hpp"
#include "OpenSHC/Map/Buildings/BuildingType.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_LowLevelMemory.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"

namespace OpenSHC {
namespace Map {

    using OpenSHC::Map::Buildings::Building;
    using OpenSHC::Map::Buildings::BuildingLogicalState;

    // FUNCTION: STRONGHOLDCRUSADER 0x0041A460
    void Buildings::VersionUpgradeDestroyDrawbridgesInFirst10Buildings()
    {
        for (int buildingID = 1; buildingID < 2000; ++buildingID) {
            if (DAT_BuildingsState.buildings[buildingID].logicalState != (BuildingLogicalState)0
                && DAT_BuildingsState.buildings[buildingID].buildingType == Buildings::BT_DRAWBRIDGE) {
                MACRO_CALL_MEMBER(TileMapState_Func::clearDrawBridgeWater, (&DAT_TileMapState))(
                    DAT_BuildingsState.buildings[buildingID].x,
                    DAT_BuildingsState.buildings[buildingID].y);
                MACRO_CALL_MEMBER(TileMapState_Func::clearBuildingDisplayFlagsAndEntities, (&DAT_TileMapState))(
                    buildingID, 1);
                int x = DAT_BuildingsState.buildings[buildingID].x;
                int y = DAT_BuildingsState.buildings[buildingID].y;
                int orientation = DAT_BuildingsState.buildings[buildingID].buildingVariation;
                int owner = DAT_BuildingsState.buildings[buildingID].owner;
                MACRO_CALL_MEMBER(OpenSHC::IO::LowLevelMemory_Func::fillMemory_ByteValue, (&DAT_LowLevelMemory))(
                    sizeof(Building), 0, &DAT_BuildingsState.buildings[buildingID]);
                DAT_TileMapState.buildingPlacementFail = 0;
                DAT_TileMapState.skipPlacementCheck = 1;
                MACRO_CALL_MEMBER(TileMapState_Func::placeBuilding, (&DAT_TileMapState))(
                    owner, x, y, Map::M_MAPPER_DRAWBRIDGE, 5, orientation);
            }
        }
    }

}
}
