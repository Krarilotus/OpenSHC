#include "../TileMapState.func.hpp"

#include "OpenSHC/Map/Buildings/BuildingsState.func.hpp"
#include "OpenSHC/Map/Navigation/PathFindingState.func.hpp"
#include "OpenSHC/Map/Units/UnitsState.func.hpp"
#include "OpenSHC/UI/MinimapViewState.func.hpp"
#include "OpenSHC/Commands/MappersEnum.hpp"
#include "OpenSHC/Map/LogicHelpers/WallOwner.hpp"
#include "OpenSHC/Map/MapConstants.hpp"
#include "OpenSHC/Map/Walls/WallConstants.hpp"
#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_LandscapeState.hpp"
#include "OpenSHC/Globals/DAT_MinimapViewState.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

#include "core/Fixes.hpp"

namespace OpenSHC {
namespace Map {

    using OpenSHC::Map::LogicHelpers::L_BORDER;
    using OpenSHC::Map::LogicHelpers::L_BORDER_EDGE;
    using OpenSHC::Map::LogicHelpers::L_BOULDERS;
    using OpenSHC::Map::LogicHelpers::L_CRENEL;
    using OpenSHC::Map::LogicHelpers::L_CRENEL_VARIATIONUnk;
    using OpenSHC::Map::LogicHelpers::L_IRON;
    using OpenSHC::Map::LogicHelpers::L_KEEP_NON_MANOR_HOUSE;
    using OpenSHC::Map::LogicHelpers::L_PEBBLES;
    using OpenSHC::Map::LogicHelpers::L_PLAIN2_AND_PITCH;
    using OpenSHC::Map::LogicHelpers::L_STAIRS;
    using OpenSHC::Map::LogicHelpers::L_TREE;
    using OpenSHC::Map::LogicHelpers::L_UNKNOWN_WALL_RELATED;
    using OpenSHC::Map::LogicHelpers::L_WALL_OR_GATEHOUSE;
    using OpenSHC::Map::LogicHelpers::WO_OWNER_MASK;
    using OpenSHC::Map::Walls::WALL_HIGH_CRENAL_HEIGHT;
    using OpenSHC::Map::Walls::WALL_HIGH_HEIGHT;
    using OpenSHC::Map::Walls::WALL_LOW_CRENAL_HEIGHT;
    using OpenSHC::Map::Walls::WALL_LOW_HEIGHT;

#if OPENSHC_FIXES
    // build-over-workers: how far around a new wall tile a free spot is looked for, and the most units on one tile
    // that are moved.
    int const WALL_UNITS_SEARCH_RADIUS = 16;
    int const WALL_UNITS_SEARCH_SIZE = (2 * WALL_UNITS_SEARCH_RADIUS + 1) * (2 * WALL_UNITS_SEARCH_RADIUS + 1) - 1;
    int const WALL_UNITS_PER_TILE = 64;

    // Offsets around a tile, nearest first (then by dy, then by dx), so the first free one is the closest.
    struct WallUnitsOffset {
        int dx;
        int dy;
        int distance;
    };
    static WallUnitsOffset wallUnitsOffsets[WALL_UNITS_SEARCH_SIZE];
    static bool wallUnitsOffsetsReady = false;

    static bool wallUnitsOffsetBefore(WallUnitsOffset const& a, WallUnitsOffset const& b)
    {
        if (a.distance != b.distance) {
            return a.distance < b.distance;
        }
        if (a.dy != b.dy) {
            return a.dy < b.dy;
        }
        return a.dx < b.dx;
    }

    static void prepareWallUnitsOffsets()
    {
        int count = 0;
        for (int dy = -WALL_UNITS_SEARCH_RADIUS; dy <= WALL_UNITS_SEARCH_RADIUS; ++dy) {
            for (int dx = -WALL_UNITS_SEARCH_RADIUS; dx <= WALL_UNITS_SEARCH_RADIUS; ++dx) {
                if (dx == 0 && dy == 0) {
                    continue;
                }
                WallUnitsOffset const offset = { dx, dy, dx * dx + dy * dy };
                int i = count++;
                while (i > 0 && wallUnitsOffsetBefore(offset, wallUnitsOffsets[i - 1])) {
                    wallUnitsOffsets[i] = wallUnitsOffsets[i - 1];
                    --i;
                }
                wallUnitsOffsets[i] = offset;
            }
        }
        wallUnitsOffsetsReady = true;
    }

    // Open ground a unit can stand on and walk away from: the tile, or -1.
    static int wallUnitsFreeGround(int x, int y)
    {
        if ((uint)x >= MC_MAP_XY_LIMIT || (uint)y >= MC_MAP_XY_LIMIT
            || DAT_ViewportRenderState::instance.DAT_BinaryTileMap400x400[y * MC_MAP_XY_LIMIT + x] == 0) {
            return -1;
        }
        int const tile = DAT_ViewportRenderState::instance.translationMatrix[y].addXgetTile + x;
        if (DAT_TileMapState::instance.BuildingLayer[tile] != 0) {
            return -1;
        }
        if ((DAT_TileMapState::instance.LogicLayer[tile]
                & (L_WALL_OR_GATEHOUSE | L_CRENEL | L_STAIRS | L_BORDER | L_BORDER_EDGE | L_KEEP_NON_MANOR_HOUSE))
            != 0) {
            return -1;
        }
        if (DAT_TileMapState::instance.PathLinkageLayer[tile] == 0) {
            return -1;
        }
        return tile;
    }

    // Puts a unit down on the nearest free ground, on its own side of any wall if there is one, and sends it on to
    // where it was going.
    static void moveUnitOffNewWall(int unitID)
    {
        int const x = DAT_UnitsState::instance.units[unitID].x;
        int const y = DAT_UnitsState::instance.units[unitID].y;
        int const area
            = (ushort)DAT_TileMapState::instance.PathConnectionLayer[DAT_UnitsState::instance.units[unitID].tile];
        if (!wallUnitsOffsetsReady) {
            prepareWallUnitsOffsets();
        }
        int spotX = 0;
        int spotY = 0;
        int spot = -1;
        for (int pass = area != 0 ? 0 : 1; pass < 2 && spot < 0; ++pass) {
            for (int i = 0; i < WALL_UNITS_SEARCH_SIZE; ++i) {
                int const nx = x + wallUnitsOffsets[i].dx;
                int const ny = y + wallUnitsOffsets[i].dy;
                int const tile = wallUnitsFreeGround(nx, ny);
                if (tile < 0) {
                    continue;
                }
                // first pass: the same area as the unit only
                if (pass == 0 && (ushort)DAT_TileMapState::instance.PathConnectionLayer[tile] != area) {
                    continue;
                }
                spotX = nx;
                spotY = ny;
                spot = tile;
                break;
            }
        }
        if (spot < 0) {
            return;
        }
        // build-over-workers reads unit +0xF6 as "the unit is walking"
        bool const moving = DAT_UnitsState::instance.units[unitID].tunnelerFinishedDigging != 0;
        int const destinationX = DAT_UnitsState::instance.units[unitID].destinationX_2Unk;
        int const destinationY = DAT_UnitsState::instance.units[unitID].destinationY_2Unk;
        MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setPositionOfUnit, DAT_UnitsState::ptr)(
            unitID, spotX, spotY, DAT_TileMapState::instance.HeightLayer[spot]);
        if (moving && (uint)destinationX < MC_MAP_XY_LIMIT && (uint)destinationY < MC_MAP_XY_LIMIT
            && (destinationX != spotX || destinationY != spotY)) {
            MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::setDestinationForUnit, DAT_UnitsState::ptr)(
                unitID, destinationX, destinationY, 0);
        }
    }

    // Moves the units on the ground of a tile that now carries a wall, crenellation, stairs or building out of it.
    // People standing on top of a wall that is repaired (a standing height above 0) stay.
    static void moveUnitsOffNewWall(int tile)
    {
        if (DAT_TileMapState::instance.BuildingLayer[tile] == 0
            && (DAT_TileMapState::instance.LogicLayer[tile] & (L_WALL_OR_GATEHOUSE | L_CRENEL | L_STAIRS)) == 0) {
            return;
        }
        int unitID = (ushort)DAT_TileMapState::instance.UnitLayer[tile];
        for (int guard = WALL_UNITS_PER_TILE; unitID != 0 && guard > 0; --guard) {
            int const nextUnitID = (ushort)DAT_UnitsState::instance.units[unitID].nextUnitOnTheSameTile;
            if (DAT_UnitsState::instance.units[unitID].logicalState != 0
                && DAT_UnitsState::instance.units[unitID].buildingHeight == 0) {
                moveUnitOffNewWall(unitID);
            }
            unitID = nextUnitID;
        }
    }
#endif

    // FUNCTION: STRONGHOLDCRUSADER 0x005034A0
    void TileMapState::placeDefensiveStructureTile(int playerID, int x, int y, MappersEnum mapper)
    {
        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::validateWallPlacementAtTile, this)(playerID, x, y, mapper);
        if (this->illegalBuild) {
            return;
        }

        int tile = DAT_ViewportRenderState::instance.translationMatrix[y].addXgetTile + x;
        short command = mapper;
        this->DamageLayer[tile] = 0;
        this->HeightLayer[tile] = this->DefaultHeightLayer[tile];
        if (command == OpenSHC::Commands::M_MAPPER_WALL) {
            this->HeightLayer[tile] = this->DefaultHeightLayer[tile] + WALL_HIGH_HEIGHT;
        } else if (command == OpenSHC::Commands::M_MAPPER_WOODWALL) {
            this->HeightLayer[tile] = this->DefaultHeightLayer[tile] + WALL_LOW_HEIGHT;
        } else if (command == OpenSHC::Commands::M_MAPPER_CRENAL) {
            this->LogicLayer[tile] |= L_CRENEL;
            this->HeightLayer[tile] += WALL_HIGH_CRENAL_HEIGHT;
            if ((x & 1) == 1 && (y & 1) == 0) {
                this->LogicLayer[tile] |= L_CRENEL_VARIATIONUnk;
            } else if ((x & 1) == 0 && (y & 1) == 1) {
                this->LogicLayer[tile] |= L_CRENEL_VARIATIONUnk;
            }
        } else if (command == OpenSHC::Commands::M_MAPPER_CRENAL2) {
            this->LogicLayer[tile] |= L_CRENEL;
            this->HeightLayer[tile] += WALL_LOW_CRENAL_HEIGHT;
            if ((x & 1) == 1 && (y & 1) == 0) {
                this->LogicLayer[tile] |= L_CRENEL_VARIATIONUnk;
            } else if ((x & 1) == 0 && (y & 1) == 1) {
                this->LogicLayer[tile] |= L_CRENEL_VARIATIONUnk;
            }
        } else if (command == OpenSHC::Commands::M_MAPPER_STAIR1) {
            this->LogicLayer[tile] |= L_STAIRS;
            this->HeightLayer[tile] += 80;
        } else if (command == OpenSHC::Commands::M_MAPPER_STAIR2) {
            this->LogicLayer[tile] |= L_STAIRS;
            this->HeightLayer[tile] += 64;
        } else if (command == OpenSHC::Commands::M_MAPPER_STAIR3) {
            this->LogicLayer[tile] |= L_STAIRS;
            this->HeightLayer[tile] += 48;
        } else if (command == OpenSHC::Commands::M_MAPPER_STAIR4) {
            this->LogicLayer[tile] |= L_STAIRS;
            this->HeightLayer[tile] += 32;
        } else if (command == OpenSHC::Commands::M_MAPPER_STAIR5) {
            this->LogicLayer[tile] |= L_STAIRS;
            this->HeightLayer[tile] += 16;
        }

        this->LogicLayer[tile] = this->LogicLayer[tile] & ~(L_UNKNOWN_WALL_RELATED | L_BOULDERS | L_PEBBLES | L_IRON)
            | L_WALL_OR_GATEHOUSE;
        if ((this->LogicLayer[tile] & L_PLAIN2_AND_PITCH) != 0) {
            this->LogicLayer[tile] &= ~L_PLAIN2_AND_PITCH;
            this->HeightLayer[tile] += 4;
        }
        if ((this->LogicLayer[tile] & L_TREE) != 0) {
            int organism = this->OrganismLayer[tile];
            if (organism < countof(DAT_LandscapeState::instance.trees)) {
                DAT_LandscapeState::instance.trees[organism].state = 3;
            }
        }
        if (command == OpenSHC::Commands::M_MAPPER_WOODWALL) {
            this->LogicLayer[tile] |= L_UNKNOWN_WALL_RELATED;
        }
        this->WallOwnerLayer[tile] = (this->WallOwnerLayer[tile] & ~WO_OWNER_MASK) | (playerID - 1);
        MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::updatePathLinkagesInAllEightDirections,
            DAT_PathFindingState::ptr)(y, tile);
        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::clearMoat, this)(tile);
        MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::updateWalkAndPathLayer,
            DAT_PathFindingState::ptr)(7, x, y);
        if (command != OpenSHC::Commands::M_MAPPER_STAIR1 && command != OpenSHC::Commands::M_MAPPER_STAIR2
            && command != OpenSHC::Commands::M_MAPPER_STAIR3 && command != OpenSHC::Commands::M_MAPPER_STAIR4
            && command != OpenSHC::Commands::M_MAPPER_STAIR5 && command != OpenSHC::Commands::M_MAPPER_STAIR6) {
            MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::processWallBuildingLoss,
                DAT_BuildingsState::ptr)(playerID, 1, 0, 0);
        }
        DAT_PathFindingState::instance.toggleUpdateSeparateAreaTileMap = 1;
        MACRO_CALL_MEMBER(OpenSHC::UI::MinimapViewState_Func::triggerMinimapRedraw, DAT_MinimapViewState::ptr)(1);
#if OPENSHC_FIXES
        if (OPENSHC_FIX_ACTIVE(AI_WALLS_OVER_UNITS)) {
            // Fix (build-over-workers/walls.ai_wall_units): see validateWallPlacementAtTile - whoever stood on the
            // ground of the new wall tile is moved to the nearest free ground next to it.
            moveUnitsOffNewWall(tile);
        }
#endif
    }

}
}
