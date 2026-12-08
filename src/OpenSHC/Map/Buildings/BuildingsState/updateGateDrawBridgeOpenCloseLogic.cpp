#include "../BuildingsState.func.hpp"

#include "OpenSHC/Audio/SFX/SFXState.func.hpp"
#include "OpenSHC/Map/Entities/EntityState.func.hpp"
#include "OpenSHC/Map/TileMapState.func.hpp"
#include "OpenSHC/Map/Units/TroopValueState.func.hpp"
#include "OpenSHC/Map/Entities/EntityType.hpp"
#include "OpenSHC/Map/MapConstants.hpp"
#include "OpenSHC/Map/Units/UnitType.hpp"
#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"
#include "OpenSHC/string-literals.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_CurrentBuildingID.hpp"
#include "OpenSHC/Globals/DAT_EntityState.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_SFXState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_TroopValueState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

#include "core/Fixes.hpp"

namespace OpenSHC {
namespace Map {
    namespace Buildings {

        using OpenSHC::Map::Entities::EntityType;
        using OpenSHC::Map::Units::UnitType;
        using OpenSHC::WindowsHelper::Enums::BOOLEnum;

#if OPENSHC_FIXES
        // The troop value of a ladderman, the smallest one (gatehouse-capture-fix LORD_VALUE).
        int const GATEHOUSE_LORD_TROOP_VALUE = 1;

        // smarter-gatehouses: a gatehouse with this variation has its entrances west and east of it (x - 1 and
        // x + size), any other one north and south (y - 1 and y + size).
        short const GATEHOUSE_VARIATION_ENTRANCES_ON_X = 0x50;

        // The walking area of a tile, 0 for ground nobody can walk on and outside the map.
        static int walkingAreaAt(int x, int y)
        {
            if ((uint)x >= MC_MAP_XY_LIMIT || (uint)y >= MC_MAP_XY_LIMIT) {
                return 0;
            }
            return (ushort)DAT_TileMapState::instance
                .PathConnectionLayer[DAT_ViewportRenderState::instance.translationMatrix[y].addXgetTile + x];
        }

        // detection.reachable_only: whether the unit stands in the walking area of the gatehouse itself (shared with
        // the walls joined to it) or of the tile outside one of its entrances. The area map is built with every gate
        // shut, so an open gate does not join the two sides. Buildings other than gatehouses always count.
        static bool isGatehouseReachableFrom(int buildingID, int unitID)
        {
            Building const& gate = DAT_BuildingsState::instance.buildings[buildingID];
            if (gate.buildingType != BT_GATEHOUSELARGE && gate.buildingType != BT_GATEHOUSESMALL) {
                return true;
            }
            int const unitArea
                = walkingAreaAt(DAT_UnitsState::instance.units[unitID].x, DAT_UnitsState::instance.units[unitID].y);
            if (unitArea == 0) {
                return false;
            }
            int const size = gate.widthOrHeight;
            int const centreX = gate.x + size / 2;
            int const centreY = gate.y + size / 2;
            if (walkingAreaAt(centreX, centreY) == unitArea) {
                return true;
            }
            if (gate.buildingVariation == GATEHOUSE_VARIATION_ENTRANCES_ON_X) {
                return walkingAreaAt(gate.x - 1, centreY) == unitArea
                    || walkingAreaAt(gate.x + size, centreY) == unitArea;
            }
            return walkingAreaAt(centreX, gate.y - 1) == unitArea || walkingAreaAt(centreX, gate.y + size) == unitArea;
        }
#endif

        // FUNCTION: STRONGHOLDCRUSADER 0x004224F0
        void BuildingsState::updateGateDrawBridgeOpenCloseLogic()
        {
            // Updates the gatehouse DAT_CurrentBuildingID: capturing by enemy troops and opening/closing for its owner.
            int const gateX = DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].x;
            int const gateMicroX = gateX * 8;
            int const gateY = DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].y;
            int const gateMicroY = gateY * 8;
            int t = 0;
            int defender = 0;
            int attacker = 0;
            int flagEntityID = 0;
            int const gateOwner = DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].owner;

            if (DAT_GameState::instance.gameTicksLoadBalancer % 10
                == (DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].fireRelatedRNG1 + 5) % 10) {
                // Count the troops of every player on the gatehouse and look for its flag.
                int strength[countof(DAT_GameState::instance.playerDataArray)];
                for (int p = 0; p < countof(strength); ++p) {
                    strength[p] = 0;
                }
                do {
                    MACRO_CALL_MEMBER(
                        OpenSHC::Map::TileMapState_Func::getBuildingSizeIndexMappingData, DAT_TileMapState::ptr)(
                        t, DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].widthOrHeight);
                    int const tile = DAT_ViewportRenderState::instance
                                         .translationMatrix[DAT_TileMapState::instance.buildingY + gateY]
                                         .addXgetTile
                        + DAT_TileMapState::instance.buildingX + gateX;
                    for (int unitID = DAT_TileMapState::instance.UnitLayer[tile]; unitID != 0;
                        unitID = DAT_UnitsState::instance.units[unitID].nextUnitOnTheSameTile) {
                        if (DAT_UnitsState::instance.units[unitID].isSelectable_OR_matchTime == 0) {
                            continue;
                        }
#if OPENSHC_FIXES
                        // Fix (gatehouse-capture-fix/living_gatehouse_occupants): a unit that has started dying
                        // still held or captured the gatehouse -> it no longer counts as an occupant.
                        if (OPENSHC_FIX_ACTIVE(GATEHOUSE_LIVING_OCCUPANTS)
                            && DAT_UnitsState::instance.units[unitID].dying != 0) {
                            continue;
                        }
#endif
                        int const unitOwner = DAT_UnitsState::instance.units[unitID].owner;
#if OPENSHC_FIXES
                        // Fix (gatehouse-capture-fix/living_gatehouse_occupants): a lord has troop value 0, so a
                        // gatehouse held only by an enemy lord went back to its builder -> a lord counts with the
                        // smallest troop value for his own player.
                        if (OPENSHC_FIX_ACTIVE(GATEHOUSE_LIVING_OCCUPANTS)
                            && DAT_UnitsState::instance.units[unitID].unitType == OpenSHC::Map::Units::UT_LORD) {
                            strength[unitOwner] += GATEHOUSE_LORD_TROOP_VALUE;
                        } else
#endif
                        {
                            strength[unitOwner] += MACRO_CALL_MEMBER(
                                OpenSHC::Map::Units::TroopValueState_Func::getValueOfTroopType,
                                DAT_TroopValueState::ptr)((UnitType)DAT_UnitsState::instance.units[unitID].unitType);
                        }
                        if (DAT_GameState::instance.mapAndTime.playerTeams
                                [DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].owner]
                            == DAT_GameState::instance.mapAndTime.playerTeams[unitOwner]) {
                            defender = DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].owner;
                        } else if (DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].owner != 0) {
                            attacker = unitOwner;
                        }
                    }
                    int entityID = DAT_TileMapState::instance.EntityLayer[tile];
                    int n = 0;
                    while (entityID != 0 && ++n < 10) {
                        if (DAT_EntityState::instance.entityArray[entityID].entityType
                                == OpenSHC::Map::Entities::ET_FLAG_1
                            || DAT_EntityState::instance.entityArray[entityID].entityType
                                == OpenSHC::Map::Entities::ET_FLAG_4
                            || DAT_EntityState::instance.entityArray[entityID].entityType
                                == OpenSHC::Map::Entities::ET_FLAG_2
                            || DAT_EntityState::instance.entityArray[entityID].entityType
                                == OpenSHC::Map::Entities::ET_FLAG_3) {
                            flagEntityID = entityID;
                        }
                        if (entityID == DAT_EntityState::instance.entityArray[entityID].nextEntityOnThisTileByID) {
                            break;
                        }
                        entityID = DAT_EntityState::instance.entityArray[entityID].nextEntityOnThisTileByID;
                    }
                    ++t;
                } while (t < DAT_TileMapState::instance.constructionTileCount);

                int flagColor = 0;
                int newController = 0;
                if (defender != 0) {
                    if (DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].field_0x2c6 == 0
                        || attacker == 0) {
                        // Defended, the owner keeps or regains control
                        DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].field_0x2c6 = 0;
                        flagColor = defender;
                        newController = 0;
                    }
                } else if (attacker != 0) {
                    // Undefended and attacked, the strongest player captures the gatehouse
                    if (flagEntityID == 0) {
                        MACRO_CALL_MEMBER(
                            OpenSHC::Map::Entities::EntityState_Func::spawnProjectileEntity, DAT_EntityState::ptr)(0,
                            DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].owner,
                            DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].owner,
                            DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].x * 8,
                            DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].y * 8,
                            DAT_TileMapState::instance
                                    .HeightLayer[DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance]
                                            .currentTilePositionAdjusted]
                                + 30,
                            DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].x * 8,
                            DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].y * 8,
                            DAT_TileMapState::instance
                                    .HeightLayer[DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance]
                                            .currentTilePositionAdjusted]
                                + 30,
                            OpenSHC::Map::Entities::ET_FLAG_1, 0);
                    }
                    int strongest = DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].owner;
                    int strongestStrength = 0;
                    for (int p = 1; p < countof(strength); ++p) {
                        if (strength[p] > strongestStrength) {
                            strongestStrength = strength[p];
                            strongest = p;
                        }
                    }
                    flagColor = strongest;
                    newController = strongest;
                }

                if (flagColor != 0 && flagEntityID != 0) {
                    // Color all flags on the gatehouse.
                    int t2 = 0;
                    do {
                        MACRO_CALL_MEMBER(
                            OpenSHC::Map::TileMapState_Func::getBuildingSizeIndexMappingData, DAT_TileMapState::ptr)(
                            t2, DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].widthOrHeight);
                        int entityID
                            = DAT_TileMapState::instance
                                  .EntityLayer[DAT_ViewportRenderState::instance
                                                   .translationMatrix[DAT_TileMapState::instance.buildingY + gateY]
                                                   .addXgetTile
                                      + DAT_TileMapState::instance.buildingX + gateX];
                        int n = 0;
                        while (entityID != 0 && ++n < 10) {
                            if (DAT_EntityState::instance.entityArray[entityID].entityType
                                    == OpenSHC::Map::Entities::ET_FLAG_1
                                || DAT_EntityState::instance.entityArray[entityID].entityType
                                    == OpenSHC::Map::Entities::ET_FLAG_4
                                || DAT_EntityState::instance.entityArray[entityID].entityType
                                    == OpenSHC::Map::Entities::ET_FLAG_2
                                || DAT_EntityState::instance.entityArray[entityID].entityType
                                    == OpenSHC::Map::Entities::ET_FLAG_3) {
                                DAT_EntityState::instance.entityArray[entityID].colorUnk = flagColor;
                            }
                            if (entityID == DAT_EntityState::instance.entityArray[entityID].nextEntityOnThisTileByID) {
                                break;
                            }
                            entityID = DAT_EntityState::instance.entityArray[entityID].nextEntityOnThisTileByID;
                        }
                        ++t2;
                    } while (t2 < DAT_TileMapState::instance.constructionTileCount);
                }
                if (newController != 0) {
                    if (DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].field_0x2c6
                            != newController
                        && DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].owner
                            == DAT_GameSynchronyState::instance.currentPlayerSlotID) {
                        MACRO_CALL_MEMBER(OpenSHC::Audio::SFX::SFXState_Func::playWAVSFX, DAT_SFXState::ptr)(
                            SFX_WeLostControlOfAGatehouse);
                    }
                    DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].field_0x2c6 = newController;
                    DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].gateCommand
                        = OpenSHC::Map::Buildings::Enums::GC_OPEN;
                    MACRO_CALL_MEMBER(
                        OpenSHC::Map::Buildings::BuildingsState_Func::applyGateOrDrawbridgeOpenCloseChange, this)(
                        DAT_CurrentBuildingID::instance, TRUE, FALSE);
                }
            }

            if (DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].field_0x2c6 != 0) {
                // Captured gatehouses are released once the owner is back in control
                if (DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].field_0x2c6
                    == DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].owner) {
                    DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].field_0x2c6 = 0;
                }
                return;
            }

            if (DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].gateKeepClosedTimer > 0) {
                --DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].gateKeepClosedTimer;
                if (DAT_GameState::instance.playerDataArray[gateOwner].enemies == 0) {
                    DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].gateKeepClosedTimer = 0;
                }
            }
            // Gatehouses of players without human or AI control are not operated
            if (DAT_GameSynchronyState::instance.currentPlayerFullIDArray
                        [DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].owner]
                    == -1
                && (DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].field_0x2c6 == 0
                    || DAT_GameSynchronyState::instance.currentPlayerFullIDArray
                            [DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].field_0x2c6]
                        == -1)
                && DAT_GameState::instance.playerDataArray[gateOwner].aiPlayerState == 0) {
                DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].gateCloseOpenTimer = 0;
            }
            if (DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].gateCloseOpenTimer < 0) {
                return;
            }
            if (DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].gateCloseOpenTimer > 0) {
                --DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].gateCloseOpenTimer;
                return;
            }
            if (DAT_GameState::instance.gameTicksLoadBalancer % 50
                != DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].fireRelatedRNG1 % 50) {
                return;
            }

            // Close the gate when enemies come near, open it again when they have been gone for a while.
            bool enemyNear = false;
            for (int i = 0; i < DAT_GameState::instance.playerDataArray[gateOwner].enemies; ++i) {
                int const enemyID = DAT_GameState::instance.playerDataArray[gateOwner].enemyIDArray[i];
                if (DAT_UnitsState::instance.units[enemyID].uid
                        != DAT_GameState::instance.mapAndTime.playerEnemenyUnitUIDShortList[gateOwner][i]
                    || DAT_UnitsState::instance.units[enemyID].unitType == OpenSHC::Map::Units::UT_LIONSHWOLF
                    || DAT_UnitsState::instance.units[enemyID].isSelectable_OR_matchTime == 0) {
                    continue;
                }
#if OPENSHC_FIXES
                if (OPENSHC_FIX_ACTIVE(GATEHOUSE_DETECTION_CENTRED)
                    || OPENSHC_FIX_ACTIVE(GATEHOUSE_DETECTION_REACHABLE)) {
                    int centre = 0;
                    if (OPENSHC_FIX_ACTIVE(GATEHOUSE_DETECTION_CENTRED)) {
                        // Fix (smarter-gatehouses/detection.centred): the distance was measured from the gatehouse's
                        // corner tile, so a gate closed early for enemies on two of its sides and late on the other
                        // two -> it is measured from the middle of the footprint, with the same range.
                        // half the footprint in micro units (8 to a tile)
                        centre
                            = DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].widthOrHeight * 4;
                    }
                    int distanceX = DAT_UnitsState::instance.units[enemyID].microXPosition - gateMicroX - centre;
                    if (distanceX < 0) {
                        distanceX = -distanceX;
                    }
                    int distanceY = DAT_UnitsState::instance.units[enemyID].microYPosition - gateMicroY - centre;
                    if (distanceY < 0) {
                        distanceY = -distanceY;
                    }
                    if (distanceX < 200 && distanceY < 200) {
                        // Fix (smarter-gatehouses/detection.reachable_only): enemies on ground that does not connect
                        // to the gatehouse (across water, on cliffs) kept its gate shut -> only an enemy that can
                        // walk up to the gatehouse closes it.
                        if (!OPENSHC_FIX_ACTIVE(GATEHOUSE_DETECTION_REACHABLE)
                            || isGatehouseReachableFrom(DAT_CurrentBuildingID::instance, enemyID)) {
                            enemyNear = true;
                            break;
                        }
                    }
                    continue;
                }
#endif
                int distanceX;
                if (gateMicroX > DAT_UnitsState::instance.units[enemyID].microXPosition) {
                    distanceX = gateMicroX - DAT_UnitsState::instance.units[enemyID].microXPosition;
                } else {
                    distanceX = DAT_UnitsState::instance.units[enemyID].microXPosition - gateMicroX;
                }
                int distanceY;
                if (gateMicroY > DAT_UnitsState::instance.units[enemyID].microYPosition) {
                    distanceY = gateMicroY - DAT_UnitsState::instance.units[enemyID].microYPosition;
                } else {
                    distanceY = DAT_UnitsState::instance.units[enemyID].microYPosition - gateMicroY;
                }
                int distance;
                if (distanceX >= distanceY) {
                    distance = distanceX;
                } else {
                    distance = distanceY;
                }
                if (distance < 200) {
                    enemyNear = true;
                    break;
                }
            }
            if (enemyNear) {
                DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].gateKeepClosedTimer = 1200;
                if (DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].gatePhase
                    == OpenSHC::Map::Buildings::Enums::GP_OPEN) {
                    DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].gateCommand
                        = OpenSHC::Map::Buildings::Enums::GC_CLOSE;
                    DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].field_0x2b6 = 10;
                    MACRO_CALL_MEMBER(
                        OpenSHC::Map::Buildings::BuildingsState_Func::applyGateOrDrawbridgeOpenCloseChange, this)(
                        DAT_CurrentBuildingID::instance, FALSE, FALSE);
                }
            } else if (DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].gateKeepClosedTimer == 0
                && DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].gatePhase
                    == OpenSHC::Map::Buildings::Enums::GP_CLOSED) {
                DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].gateCommand
                    = OpenSHC::Map::Buildings::Enums::GC_OPEN;
                MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::applyGateOrDrawbridgeOpenCloseChange,
                    this)(DAT_CurrentBuildingID::instance, TRUE, FALSE);
            }
            if (DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].gatePhase
                == OpenSHC::Map::Buildings::Enums::GP_OPEN) {
                MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::applyGateOrDrawbridgeOpenCloseChange,
                    this)(DAT_CurrentBuildingID::instance, TRUE, FALSE);
                return;
            }
            if (DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].gatePhase
                == OpenSHC::Map::Buildings::Enums::GP_CLOSED) {
                MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::applyGateOrDrawbridgeOpenCloseChange,
                    this)(DAT_CurrentBuildingID::instance, FALSE, FALSE);
            }
        }

    }
}
}
