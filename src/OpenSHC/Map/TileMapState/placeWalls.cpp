#include "../TileMapState.func.hpp"

#include "OpenSHC/Game/GameStateStructures.func.hpp"
#include "OpenSHC/Map/Buildings/BuildingsState.func.hpp"
#include "OpenSHC/Map/Navigation/PathFindingState.func.hpp"
#include "OpenSHC/Map/WallAndPitchState.func.hpp"
#include "OpenSHC/UI/MinimapViewState.func.hpp"
#include "OpenSHC/Map/LogicHelpers/WallOwner.hpp"
#include "OpenSHC/Map/MapConstants.hpp"
#include "OpenSHC/Map/Units/States/UnitState.hpp"
#include "OpenSHC/Map/Units/UnitType.hpp"
#include "OpenSHC/Map/Walls/WallConstants.hpp"
#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_LandscapeState.hpp"
#include "OpenSHC/Globals/DAT_MinimapViewState.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"
#include "OpenSHC/Globals/DAT_WallAndPitchState.hpp"

#include "core/Fixes.hpp"

namespace OpenSHC {
namespace Map {

    using OpenSHC::Map::LogicHelpers::L_BOULDERS;
    using OpenSHC::Map::LogicHelpers::L_CRENEL;
    using OpenSHC::Map::LogicHelpers::L_CRENEL_VARIATIONUnk;
    using OpenSHC::Map::LogicHelpers::L_IRON;
    using OpenSHC::Map::LogicHelpers::L_PEBBLES;
    using OpenSHC::Map::LogicHelpers::L_PLAIN2_AND_PITCH;
    using OpenSHC::Map::LogicHelpers::L_STAIRS;
    using OpenSHC::Map::LogicHelpers::L_STOCKPILEUnk;
    using OpenSHC::Map::LogicHelpers::L_TREE;
    using OpenSHC::Map::LogicHelpers::L_UNKNOWN_WALL_RELATED;
    using OpenSHC::Map::LogicHelpers::L_WALL_OR_GATEHOUSE;

    using OpenSHC::Map::LogicHelpers::WO_OWNER_MASK;
    using OpenSHC::Map::Units::UnitType;
    using OpenSHC::Map::Units::States::UnitState;
    using OpenSHC::Map::Walls::WALL_HIGH_CRENAL_HEIGHT;
    using OpenSHC::Map::Walls::WALL_HIGH_HEIGHT;
    using OpenSHC::Map::Walls::WALL_LOW_CRENAL_HEIGHT;
    using OpenSHC::Map::Walls::WALL_LOW_HEIGHT;

#if OPENSHC_FIXES
    // smarter-walls crenellationHeights: a crenellation stands this much above the wall beside it, stairs step by
    // this much, and steps 1-3 counted down from the wall get a tall crenellation, lower ones a low one.
    int const CRENEL_ABOVE_WALL = 8;
    int const STAIRS_STEP = 16;
    int const STAIRS_TALL_UP_TO = 3;

    // The neighbours in the order smarter-walls visits them (it keeps the first of equal candidates).
    int const NEIGHBOURS[8][2]
        = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { 1, -1 }, { -1, 1 }, { -1, -1 } };
    int const STRAIGHT_NEIGHBOURS[4][2] = { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 } };
    int const DIAGONAL_NEIGHBOURS[4][2] = { { 1, -1 }, { 1, 1 }, { -1, 1 }, { -1, -1 } };

    // A tile of the wall family that counts for a crenellation's height (not a stockpile, tower or gatehouse): its
    // flags and its height before any damage.
    static bool crenelWallPiece(TileMapState& map, int x, int y, uint& logic, int& height)
    {
        if ((uint)x >= MC_MAP_XY_LIMIT || (uint)y >= MC_MAP_XY_LIMIT
            || DAT_ViewportRenderState::instance.DAT_BinaryTileMap400x400[y * MC_MAP_XY_LIMIT + x] == 0) {
            return false;
        }
        int const tile = DAT_ViewportRenderState::instance.translationMatrix[y].addXgetTile + x;
        logic = map.LogicLayer[tile];
        if ((logic & L_WALL_OR_GATEHOUSE) == 0 || (logic & L_STOCKPILEUnk) != 0 || map.BuildingLayer[tile] != 0) {
            return false;
        }
        height = map.HeightLayer[tile] + (uchar)map.DamageLayer[tile];
        return true;
    }

    // Which step a stairs tile is, counted from the top: climb to the straight neighbour one step higher until there
    // is none.
    static int stairsStepFromTop(TileMapState& map, int x, int y, int height)
    {
        int step = 1;
        for (int climb = 0; climb < 8; ++climb) {
            bool found = false;
            for (int d = 0; d < 4 && !found; ++d) {
                int const nx = x + STRAIGHT_NEIGHBOURS[d][0];
                int const ny = y + STRAIGHT_NEIGHBOURS[d][1];
                uint logic;
                int h;
                if (crenelWallPiece(map, nx, ny, logic, h) && (logic & L_STAIRS) != 0
                    && abs(h - height - STAIRS_STEP) <= 2) {
                    x = nx;
                    y = ny;
                    height = h;
                    found = true;
                }
            }
            if (!found) {
                return step;
            }
            ++step;
        }
        return step;
    }

    // smarter-walls crenellationHeights: how tall a crenellation at x, y is from what it stands next to, 0 when
    // nothing tells (the game's rule applies then). Walls first, any of the eight neighbours: the tallest one (before
    // damage) plus 8, low when that wall is low. Else stairs, the straight neighbours, or the diagonal ones when there
    // is none: the lowest step beside it - tall for steps 1-3 from the top, low below. Else crenellations: as tall as
    // the tallest one beside it. Towers and gatehouses do not count.
    static int crenellationHeight(TileMapState& map, int x, int y, bool& low)
    {
        if ((uint)x >= MC_MAP_XY_LIMIT || (uint)y >= MC_MAP_XY_LIMIT
            || DAT_ViewportRenderState::instance.DAT_BinaryTileMap400x400[y * MC_MAP_XY_LIMIT + x] == 0) {
            return 0;
        }
        int const base = map.DefaultHeightLayer[DAT_ViewportRenderState::instance.translationMatrix[y].addXgetTile + x];
        int wall = -1;
        bool wallLow = false;
        int crenel = -1;
        bool crenelLow = false;
        for (int d = 0; d < 8; ++d) {
            uint logic;
            int height;
            if (!crenelWallPiece(map, x + NEIGHBOURS[d][0], y + NEIGHBOURS[d][1], logic, height)
                || (logic & L_STAIRS) != 0) {
                continue;
            }
            if ((logic & L_CRENEL) != 0) {
                if (height > crenel) {
                    crenel = height;
                    crenelLow = (logic & L_UNKNOWN_WALL_RELATED) != 0;
                }
            } else if (height > wall) {
                wall = height;
                wallLow = (logic & L_UNKNOWN_WALL_RELATED) != 0;
            }
        }
        if (wall >= 0) {
            low = wallLow;
            return wall + CRENEL_ABOVE_WALL > 255 ? 255 : wall + CRENEL_ABOVE_WALL;
        }
        for (int ring = 0; ring < 2; ++ring) {
            int const(*neighbours)[2] = ring == 0 ? STRAIGHT_NEIGHBOURS : DIAGONAL_NEIGHBOURS;
            int best = -1;
            int bestHeight = 0;
            for (int d = 0; d < 4; ++d) {
                uint logic;
                int height;
                if (crenelWallPiece(map, x + neighbours[d][0], y + neighbours[d][1], logic, height)
                    && (logic & L_STAIRS) != 0 && (best < 0 || height < bestHeight)) {
                    best = d;
                    bestHeight = height;
                }
            }
            if (best >= 0) {
                low = stairsStepFromTop(map, x + neighbours[best][0], y + neighbours[best][1], bestHeight)
                    > STAIRS_TALL_UP_TO;
                int const height = base + (low ? WALL_LOW_CRENAL_HEIGHT : WALL_HIGH_CRENAL_HEIGHT);
                return height > 255 ? 255 : height;
            }
        }
        if (crenel >= 0) {
            low = crenelLow;
            return crenel;
        }
        return 0;
    }

    enum CrenellationRepair { CR_NONE, CR_REPAIRED, CR_REPAIRED_BEFORE };

    // smarter-walls crenellations: what a stone wall drawn over a crenellation tile does to it. A damaged one (or one
    // below its height) gets its height back, an intact one is left to the game, which turns it into wall - unless
    // this wall repaired it a moment ago.
    static CrenellationRepair repairCrenellation(TileMapState& map, int tile, int x, int y, int& lastRepaired)
    {
        uint const logic = map.LogicLayer[tile];
        if ((logic & L_WALL_OR_GATEHOUSE) == 0 || (logic & L_STOCKPILEUnk) != 0) {
            return CR_NONE;
        }
        // the game's own crenellation heights: low beside low walls, tall otherwise
        int height = map.DefaultHeightLayer[tile]
            + ((logic & L_UNKNOWN_WALL_RELATED) != 0 ? WALL_LOW_CRENAL_HEIGHT : WALL_HIGH_CRENAL_HEIGHT);
        if (OPENSHC_FIX_ACTIVE(WALL_CRENELLATION_HEIGHTS)) {
            // with crenellationHeights, the height its neighbours give it
            bool low;
            int const ruleHeight = crenellationHeight(map, x, y, low);
            if (ruleHeight > 0) {
                height = ruleHeight;
            }
        }
        if (map.DamageLayer[tile] == 0 && map.HeightLayer[tile] >= height) {
            return lastRepaired == tile ? CR_REPAIRED_BEFORE : CR_NONE;
        }
        map.HeightLayer[tile] = height > 255 ? 255 : height;
        map.DamageLayer[tile] = 0;
        lastRepaired = tile;
        return CR_REPAIRED;
    }
#endif

    // FUNCTION: STRONGHOLDCRUSADER 0x00502F30
    void TileMapState::placeWalls(
        int playerID, int x1, int y1, int x2, int y2, MappersEnumShort wallType, int tileCountUnk)
    {
        int budget = 0;
        int wallCount = 0;
        int placed = 0;
#if OPENSHC_FIXES
        int lastRepairedCrenel = -1;
#endif
        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::validateWallBuildPath, this)(
            playerID, x1, y1, x2, y2, wallType);
        if (this->illegalBuild != FALSE) {
            return;
        }

        this->constructionTileCount = MACRO_CALL_MEMBER(
            OpenSHC::Game::GameStateStructures_Func::getWallTilesThatCanBeBuilt, DAT_GameState::ptr)(playerID, 4);
        int overshoot = 2;
        if (wallType == OpenSHC::Commands::M_MAPPER_STAIR) {
            budget = this->maxWallHeightInPath;
        }
        if (playerID == DAT_GameSynchronyState::instance.currentPlayerSlotID) {
            MACRO_CALL_MEMBER(
                OpenSHC::Map::WallAndPitchState_Func::resetWallPlacementInfo, DAT_WallAndPitchState::ptr)();
        }

        int upY = y1 - y2;
        int leftX = x1 - x2;
        int downY = y2 - y1;
        int rightX = x2 - x1;
        int x = x1;
        int y = y1;
        int* translation = &DAT_ViewportRenderState::instance.translationMatrix[y1].addXgetTile;
        do {
            if (wallType == OpenSHC::Commands::M_MAPPER_STAIR && budget < 24) {
                break;
            }
            if (placed >= tileCountUnk || wallCount > this->constructionTileCount) {
                break;
            }
            placed++;
            int const tile = *translation + x;
            BOOLEnum towerNeighbours = FALSE;
            if (wallType == OpenSHC::Commands::M_MAPPER_STAIR && (this->LogicLayer[tile] & L_WALL_OR_GATEHOUSE) != 0) {
                break;
            }
            BOOLEnum applyWall = FALSE;
            BOOLEnum overCrenel = FALSE;
            if (wallType == OpenSHC::Commands::M_MAPPER_WALL && (this->LogicLayer[tile] & L_CRENEL) != 0) {
                overCrenel = TRUE;
            }
            if ((this->LogicLayer[tile] & L_WALL_OR_GATEHOUSE) == 0 || this->DamageLayer[tile] != 0 || overCrenel) {
                if (playerID == DAT_GameSynchronyState::instance.currentPlayerSlotID) {
                    MACRO_CALL_MEMBER(OpenSHC::Map::WallAndPitchState_Func::addWallPlacementInfoForTile,
                        DAT_WallAndPitchState::ptr)(tile);
                }
                if (!overCrenel) {
                    applyWall = TRUE;
                }
#if OPENSHC_FIXES
                CrenellationRepair crenelRepair = CR_NONE;
                if (OPENSHC_FIX_ACTIVE(WALL_CRENELLATIONS) && overCrenel) {
                    // Fix (smarter-walls/crenellations): a stone wall drawn over a damaged crenellation replaced it
                    // with plain wall -> a damaged crenellation is repaired as a crenellation; an intact one is
                    // still turned into wall, unless it was repaired a moment ago by this same wall.
                    crenelRepair = repairCrenellation(*this, tile, x, y, lastRepairedCrenel);
                }
                if (crenelRepair == CR_REPAIRED) {
                    MACRO_CALL_MEMBER(
                        OpenSHC::Map::Navigation::PathFindingState_Func::updatePathLinkagesInAllEightDirections,
                        DAT_PathFindingState::ptr)(y, tile);
                    MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::clearMoat, this)(tile);
                    MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::updateWalkAndPathLayer,
                        DAT_PathFindingState::ptr)(7, x, y);
                } else if (crenelRepair == CR_REPAIRED_BEFORE) {
                    // repaired earlier in this wall (the end tile is visited twice): left as it is
                } else
#endif
                {
                    if (this->DamageLayer[tile] != 0 || overCrenel) {
                        this->DamageLayer[tile] = 0;
                        this->HeightLayer[tile] = this->DefaultHeightLayer[tile];
                        if (overCrenel) {
                            this->LogicLayer[tile]
                                = this->LogicLayer[tile] & ~(L_CRENEL | L_CRENEL_VARIATIONUnk) | L_WALL_OR_GATEHOUSE;
                        }
                    }

                    if (wallType == OpenSHC::Commands::M_MAPPER_WALL) {
                        this->HeightLayer[tile] += WALL_HIGH_HEIGHT;
                    } else if (wallType == OpenSHC::Commands::M_MAPPER_WOODWALL) {
                        this->HeightLayer[tile] += WALL_LOW_HEIGHT;
                    } else if (wallType == OpenSHC::Commands::M_MAPPER_CRENAL) {
                        this->LogicLayer[tile] |= L_CRENEL;
#if OPENSHC_FIXES
                        bool crenelLow = false;
                        int const crenelHeight = OPENSHC_FIX_ACTIVE(WALL_CRENELLATION_HEIGHTS)
                            ? crenellationHeight(*this, x, y, crenelLow)
                            : 0;
                        if (crenelHeight > 0) {
                            // Fix (smarter-walls/crenellationHeights): a new crenellation was always 0x62 (or 0x44
                            // beside low walls) above the ground, which is 8 above a wall only on flat ground -> it
                            // is made as tall as the wall, stairs or crenellations beside it say.
                            this->HeightLayer[tile] = crenelHeight;
                            if (crenelLow) {
                                towerNeighbours = TRUE;
                            }
                        } else
#endif
                        {
                            if (MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::hasOnlyTowerNeighborsNoWalls, this)(
                                    tile, y)) {
                                this->HeightLayer[tile] += WALL_LOW_CRENAL_HEIGHT;
                                towerNeighbours = TRUE;
                            } else {
                                this->HeightLayer[tile] += WALL_HIGH_CRENAL_HEIGHT;
                            }
                        }
                        if ((x & 1) != 0 && (y & 1) == 0) {
                            this->LogicLayer[tile] |= L_CRENEL_VARIATIONUnk;
                        } else if ((x & 1) == 0 && (y & 1) != 0) {
                            this->LogicLayer[tile] |= L_CRENEL_VARIATIONUnk;
                        }
                    } else if (wallType == OpenSHC::Commands::M_MAPPER_STAIR) {
                        int const steps = budget - this->HeightLayer[tile] - 16;
                        if (steps > 0) {
                            this->LogicLayer[tile] |= L_STAIRS;
                            this->HeightLayer[tile] += steps;
                        } else {
                            applyWall = FALSE;
                        }
                    }

                    if (applyWall || overCrenel) {
                        if (applyWall && !overCrenel) {
                            wallCount++;
                            this->LogicLayer[tile]
                                = this->LogicLayer[tile] & ~(L_UNKNOWN_WALL_RELATED | L_BOULDERS | L_PEBBLES | L_IRON)
                                | L_WALL_OR_GATEHOUSE;
                            short const unit = this->UnitLayer[tile];
                            if (unit != 0
                                && DAT_UnitsState::instance.units[unit].unitType == OpenSHC::Map::Units::UT_CHICKEN) {
                                DAT_UnitsState::instance.units[unit].state.generic
                                    = OpenSHC::Map::Units::States::US_DISAPPEAR;
                                DAT_UnitsState::instance.units[unit].updateTickTracker = 0;
                                DAT_UnitsState::instance.units[unit].disappearFadeAlphaCountdown = 0;
                            }
                            if ((this->LogicLayer[tile] & L_PLAIN2_AND_PITCH) != 0) {
                                this->LogicLayer[tile] &= ~L_PLAIN2_AND_PITCH;
                                this->HeightLayer[tile] += 4;
                            }
                            if ((this->LogicLayer[tile] & L_TREE) != 0) {
                                int const organism = this->OrganismLayer[tile];
                                if (organism < 2000) {
                                    switch (DAT_LandscapeState::instance.trees[organism].treeType) {
                                    case OpenSHC::Map::Trees::TT_SHRUB_NEEDLE_PALM_A:
                                    case OpenSHC::Map::Trees::TT_SHRUB_NEEDLE_PALM_B:
                                    case OpenSHC::Map::Trees::TT_SHRUB_NEEDLE_PALM_C:
                                    case OpenSHC::Map::Trees::TT_SHRUB_NEEDLE_PALM_D:
                                    case OpenSHC::Map::Trees::TT_SHRUB_NEEDLE_PALM_E:
                                    case OpenSHC::Map::Trees::TT_SHRUB_PYGMY_A:
                                    case OpenSHC::Map::Trees::TT_SHRUB_PYGMY_B:
                                    case OpenSHC::Map::Trees::TT_SHRUB_PYGMY_C:
                                    case OpenSHC::Map::Trees::TT_SHRUB_PYGMY_D:
                                    case OpenSHC::Map::Trees::TT_SHRUB_PYGMY_E:
                                    case OpenSHC::Map::Trees::TT_SHRUB_PIPE_CACTUS:
                                    case OpenSHC::Map::Trees::TT_SHRUB_SUCCULENT:
                                    case OpenSHC::Map::Trees::TT_SHRUB_CYCAD:
                                    case OpenSHC::Map::Trees::TT_SHRUB_PRICKLYPEAR:
                                        DAT_LandscapeState::instance.trees[organism].state = 3;
                                    }
                                }
                            }
                            if (wallType == OpenSHC::Commands::M_MAPPER_WOODWALL || towerNeighbours) {
                                this->LogicLayer[tile] |= L_UNKNOWN_WALL_RELATED;
                            }
                            this->WallOwnerLayer[tile] = (this->WallOwnerLayer[tile] & ~WO_OWNER_MASK) | (playerID - 1);
                        }
                        MACRO_CALL_MEMBER(
                            OpenSHC::Map::Navigation::PathFindingState_Func::updatePathLinkagesInAllEightDirections,
                            DAT_PathFindingState::ptr)(y, tile);
                        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::clearMoat, this)(tile);
                        MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::updateWalkAndPathLayer,
                            DAT_PathFindingState::ptr)(7, x, y);
                    }
                }
            }

            int const stepX = x >= x2 ? leftX : rightX;
            int const stepY = y >= y2 ? upY : downY;
            if (wallType == OpenSHC::Commands::M_MAPPER_STAIR) {
                if (stepX > stepY) {
                    if (x >= x2) {
                        leftX -= 1;
                        x -= 1;
                        rightX += 1;
                    } else {
                        leftX += 1;
                        x += 1;
                        rightX -= 1;
                    }
                } else if (stepY > 0) {
                    if (y >= y2) {
                        y -= 1;
                        translation -= 3;
                        upY -= 1;
                        downY += 1;
                    } else {
                        y += 1;
                        translation += 3;
                        upY += 1;
                        downY -= 1;
                    }
                } else {
                    overshoot -= 1;
                }
            } else {
                if (stepX != 0) {
                    if (x >= x2) {
                        leftX -= 1;
                        x -= 1;
                        rightX += 1;
                    } else {
                        leftX += 1;
                        x += 1;
                        rightX -= 1;
                    }
                }
                if (stepY != 0) {
                    if (y >= y2) {
                        y -= 1;
                        translation -= 3;
                        upY -= 1;
                        downY += 1;
                    } else {
                        y += 1;
                        translation += 3;
                        upY += 1;
                        downY -= 1;
                    }
                }
                if (x == x2 && y == y2) {
                    overshoot -= 1;
                }
            }
            if (budget >= 16) {
                budget -= 16;
            }
        } while (x != x2 || y != y2 || overshoot != 0);

        if (wallType == OpenSHC::Commands::M_MAPPER_WOODWALL) {
            MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::processWallBuildingLoss,
                DAT_BuildingsState::ptr)(playerID, 0, wallCount, 0);
        } else {
            MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::processWallBuildingLoss,
                DAT_BuildingsState::ptr)(playerID, wallCount, 0, 0);
        }
        DAT_PathFindingState::instance.toggleUpdateSeparateAreaTileMap = 1;
        DAT_TileMapState::instance.field_0x554a30 = 1;
        MACRO_CALL_MEMBER(OpenSHC::UI::MinimapViewState_Func::triggerMinimapRedraw, DAT_MinimapViewState::ptr)(1);
    }

}
}
