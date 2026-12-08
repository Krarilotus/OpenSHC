#include "../TileMapState.func.hpp"

#include "OpenSHC/Map/Navigation/PathFindingState.func.hpp"
#include "OpenSHC/Map/Units/UnitLogicState.hpp"
#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"

#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

#include "core/Fixes.hpp"

namespace OpenSHC {
namespace Map {

    using OpenSHC::Map::LogicHelpers::L_BORDER;
    using OpenSHC::Map::LogicHelpers::L_BUILDING;
    using OpenSHC::Map::LogicHelpers::L_FORD;
    using OpenSHC::Map::LogicHelpers::L_MARSH;
    using OpenSHC::Map::LogicHelpers::L_MOAT;
    using OpenSHC::Map::LogicHelpers::L_PLAIN1_AND_FARM;
    using OpenSHC::Map::LogicHelpers::L_RIVER;
    using OpenSHC::Map::LogicHelpers::L_ROCKY;
    using OpenSHC::Map::LogicHelpers::L_SEA;
    using OpenSHC::Map::LogicHelpers::L_WALL_OR_GATEHOUSE;

#if OPENSHC_FIXES
    // ai_rebuild: the damage from which a wall tile may be built over (the game: 12).
    int const AI_REBUILD_MIN_WALL_DAMAGE = 1;
#endif

    // FUNCTION: STRONGHOLDCRUSADER 0x004F94A0
    void TileMapState::validateWallPlacementAtTile(int playerID, uint x, uint y, short mapperCommand)
    {
        this->illegalBuild = TRUE;
        int tile = DAT_ViewportRenderState::instance.translationMatrix[y].addXgetTile + x;
        uint logic = this->LogicLayer[tile];
        int const building = this->BuildingLayer[tile];
#if OPENSHC_FIXES
        if (OPENSHC_FIX_ACTIVE(AI_REBUILD)) {
            // Fix (ucp2-legacy/ai_rebuild): a wall tile only counted as free once its damage reached 12, so the AI
            // left slightly damaged walls standing in its wall plans -> any damaged wall tile may be built over.
            if ((logic & L_WALL_OR_GATEHOUSE) != 0 && this->DamageLayer[tile] < AI_REBUILD_MIN_WALL_DAMAGE) {
                return;
            }
        } else
#endif
        {
            if ((logic & L_WALL_OR_GATEHOUSE) != 0 && this->DamageLayer[tile] < 12) {
                return;
            }
        }
        if ((logic & L_BUILDING) != 0) {
            return;
        }
        if (building != 0) {
            return;
        }
        if ((logic & (L_PLAIN1_AND_FARM | L_BORDER)) != 0) {
            return;
        }
        if ((logic & (L_SEA | L_ROCKY | L_RIVER | L_FORD | L_MARSH | L_MOAT)) != 0) {
            return;
        }
        if (MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::isEnemyTooCloseUnk,
                DAT_PathFindingState::ptr)(playerID, x, y, 5)) {
            return;
        }
        if (MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::findSomeSuitableLocationUnk,
                DAT_PathFindingState::ptr)(playerID, x, y, 2)) {
            return;
        }

#if OPENSHC_FIXES
        if (OPENSHC_FIX_ACTIVE(AI_WALLS_OVER_UNITS)) {
            // Fix (build-over-workers/walls.ai_wall_units): a unit standing where the AI lays a crenellation was
            // deleted, and one under any other AI wall or stairs was walled in -> nobody is removed here;
            // placeDefensiveStructureTile moves whoever stands on the tile out once it is built.
        } else
#endif
        {
            if (this->UnitLayer[tile] != 0 && (this->LogicLayer[tile] & L_WALL_OR_GATEHOUSE) == 0) {
                int const unitID = this->UnitLayer[tile];
                if (mapperCommand == OpenSHC::Commands::M_MAPPER_CRENAL
                    || mapperCommand == OpenSHC::Commands::M_MAPPER_CRENAL2) {
                    DAT_UnitsState::instance.units[unitID].logicalState = OpenSHC::Map::Units::ULS_REMOVE;
                }
            }
        }
        this->illegalBuild = FALSE;
    }

}
}
