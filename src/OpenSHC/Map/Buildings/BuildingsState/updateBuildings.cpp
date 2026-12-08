#include "../BuildingsState.func.hpp"

#include "OpenSHC/Map/TileMapState.func.hpp"
#include "OpenSHC/Map/Buildings/BuildingLogicalState.hpp"
#include "OpenSHC/Map/Buildings/BuildingType.hpp"
#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"

#include "OpenSHC/Globals/DAT_AIVState.hpp"
#include "OpenSHC/Globals/DAT_BuildingDefinedData.hpp"
#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_CurrentBuildingID.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"

#include "core/Fixes.hpp"

namespace OpenSHC {
namespace Map {
    namespace Buildings {

        using OpenSHC::Map::Buildings::BuildingLogicalState;
        using OpenSHC::Map::Buildings::BuildingType;
        using OpenSHC::WindowsHelper::Enums::BOOLEnum;

#if OPENSHC_FIXES
        namespace {

            // DOORS_DYNAMIC: a building's door is checked once every this many ticks (spread by building ID)
            int const DOOR_CHECK_TICK_MASK = 63;

            // DOORS_DYNAMIC: the building types whose workers never ask for a door check
            bool isDynamicDoorType(int buildingType)
            {
                switch (buildingType) {
                case BT_HOVEL:
                case BT_HOUSE:
                case BT_INN:
                case BT_APOTHECARY:
                case BT_ENGINEERSGUILD:
                case BT_TUNNELERSGUILD:
                case BT_MARKETPLACE:
                case BT_WELL:
                case BT_STABLES:
                case BT_CHAPEL:
                case BT_CHURCH:
                case BT_CATHEDRAL:
                case BT_WATERPOT:
                case BT_DOGCAGE:
                    return true;
                }
                return false;
            }

            // DOORS_STORAGE: the storage buildings whose door is checked too
            bool isStorageDoorType(int buildingType) { return buildingType == BT_ARMORY || buildingType == BT_GRANARY; }

        }
#endif

        // FUNCTION: STRONGHOLDCRUSADER 0x00422E20
        void BuildingsState::updateBuildings()
        {
            this->isFirstTickInLoop = DAT_GameCore::instance.performedGameTicksThisLoop == 0;

            // Every 10 ticks the number of used building slots is recomputed
            if (DAT_GameState::instance.gameTicksLoadBalancer % 10 == 5) {
                this->maxBuildingsCount = 0;
                for (DAT_CurrentBuildingID::instance = 1; DAT_CurrentBuildingID::instance < countof(this->buildings);
                    ++DAT_CurrentBuildingID::instance) {
                    if (this->buildings[DAT_CurrentBuildingID::instance].logicalState != 0) {
                        this->maxBuildingsCount = DAT_CurrentBuildingID::instance + 1;
                    }
                }
            }

            this->structCount = 0;
            for (int playerID = 0; playerID < countof(DAT_AIVState::instance.mapExtraInfo.playerTotalKillingPits);
                ++playerID) {
                DAT_AIVState::instance.mapExtraInfo.playerTotalKillingPits[playerID] = 0;
                DAT_GameState::instance.playerDataArray[playerID].dogCageCount = 0;
            }
            this->field_0x4 = 0;

            // The update functions of the building types use DAT_CurrentBuildingID
            for (DAT_CurrentBuildingID::instance = 1; DAT_CurrentBuildingID::instance < this->maxBuildingsCount;
                ++DAT_CurrentBuildingID::instance) {
                if (this->buildings[DAT_CurrentBuildingID::instance].logicalState == 0) {
                    continue;
                }
                ++this->structCount;
                if (this->buildings[DAT_CurrentBuildingID::instance].logicalState == BLS_INITIAL) {
                    this->buildings[DAT_CurrentBuildingID::instance].logicalState = BLS_NORMAL;
                    continue;
                }
                if (this->buildings[DAT_CurrentBuildingID::instance].logicalState == BLS_REMOVE) {
                    MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::deleteBuilding, this)(
                        DAT_CurrentBuildingID::instance);
                    continue;
                }

                if (this->buildings[DAT_CurrentBuildingID::instance].buildingType == BT_KILLINGPIT) {
                    ++DAT_AIVState::instance.mapExtraInfo
                          .playerTotalKillingPits[this->buildings[DAT_CurrentBuildingID::instance].owner];
                }

                // Advance the animation
                if (this->buildings[DAT_CurrentBuildingID::instance].renderAnimation != 0
                    && ++this->buildings[DAT_CurrentBuildingID::instance].animStateCounter
                            - this->buildings[DAT_CurrentBuildingID::instance].animStateCounterTracker
                        >= this->buildings[DAT_CurrentBuildingID::instance].animAdvanceThrottle) {
                    this->buildings[DAT_CurrentBuildingID::instance].animStateCounterTracker
                        = this->buildings[DAT_CurrentBuildingID::instance].animStateCounter;
                    this->buildings[DAT_CurrentBuildingID::instance].animationIndex
                        += this->buildings[DAT_CurrentBuildingID::instance].animationIncrement;
                    this->buildings[DAT_CurrentBuildingID::instance].animationActive = 1;
                } else {
                    this->buildings[DAT_CurrentBuildingID::instance].animationActive = 0;
                }

                ++this->buildings[DAT_CurrentBuildingID::instance].recruitTimer;
                if (this->buildings[DAT_CurrentBuildingID::instance].recruitTimer >= 100) {
                    this->buildings[DAT_CurrentBuildingID::instance].recruitTimer = 0;
                }
                ++this->buildings[DAT_CurrentBuildingID::instance].timeAlive;
                int const owner = DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].owner;
                if (this->buildings[DAT_CurrentBuildingID::instance].idleTimerUnk != 0) {
                    if (DAT_GameSynchronyState::instance.currentPlayerFullIDArray[owner] == -1
                        && DAT_GameSynchronyState::instance.currentAIArray[owner] != 0) {
                        --this->buildings[DAT_CurrentBuildingID::instance].idleTimerUnk;
                    } else {
                        this->buildings[DAT_CurrentBuildingID::instance].idleTimerUnk = 0;
                    }
                }
                MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::updateNeededEmployeeCount, this)(
                    DAT_CurrentBuildingID::instance);
                if (this->buildings[DAT_CurrentBuildingID::instance].field_0x194 > 0) {
                    --this->buildings[DAT_CurrentBuildingID::instance].field_0x194;
                }
                DAT_GameState::instance.playerDataArray[owner].populationCap
                    += this->buildings[DAT_CurrentBuildingID::instance].numberOfPopulationProvided;

                // Building type specific update
                DAT_BuildingDefinedData::instance
                    .BuildingUpdateFunctions[this->buildings[DAT_CurrentBuildingID::instance].buildingType]();
                if (this->buildings[DAT_CurrentBuildingID::instance].logicalState == 0) {
                    continue;
                }
#if OPENSHC_FIXES
                if (((DAT_GameState::instance.mapAndTime.totalGameTicksUnk + DAT_CurrentBuildingID::instance)
                        & DOOR_CHECK_TICK_MASK)
                        == 0
                    && ((OPENSHC_FIX_ACTIVE(DOORS_DYNAMIC)
                            && isDynamicDoorType(this->buildings[DAT_CurrentBuildingID::instance].buildingType))
                        || (OPENSHC_FIX_ACTIVE(DOORS_STORAGE)
                            && isStorageDoorType(this->buildings[DAT_CurrentBuildingID::instance].buildingType)))) {
                    // Fix (smarter-buildings/doors.dynamic): the game moves a blocked or cut-off door only when the
                    // building's workers ask for it, which houses, chapels, the market etc. never do, so their door
                    // stayed blocked -> run the game's door check for them every 64 ticks.
                    // Fix (smarter-buildings/doors.storage): the same for the granary and the armoury, whose blocked
                    // door cut off the deliveries.
                    MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::buildingIsAccessible, this)(
                        DAT_CurrentBuildingID::instance, 0);
                }
#endif

                if (DAT_TileMapState::instance.refreshRelatedTwo != 0
                    && this->buildings[DAT_CurrentBuildingID::instance].gfxOffset != 0) {
                    MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::updateBuildingGraphicsLayer,
                        DAT_TileMapState::ptr)(DAT_CurrentBuildingID::instance);
                }

                // Burning buildings take damage, grounds only burn for a while
                if (this->buildings[DAT_CurrentBuildingID::instance].fireDuration != 0) {
                    if (DAT_GameState::instance.gameTicksLoadBalancer % 20 == 5) {
                        int damage = 1;
                        switch (this->buildings[DAT_CurrentBuildingID::instance].buildingType) {
                        case BT_HOVEL:
                        case BT_WOODCUTTERSHUT:
                        case BT_HUNTERSHUT:
                        case BT_WHEATFARM:
                        case BT_HOPFARM:
                        case BT_APPLEFARM:
                        case BT_DAIRYFARM:
                            damage = 4;
                            break;
                        }
                        MACRO_CALL_MEMBER(
                            OpenSHC::Map::TileMapState_Func::processDamageToBuilding, DAT_TileMapState::ptr)(
                            this->buildings[DAT_CurrentBuildingID::instance].currentTilePositionAdjusted,
                            this->buildings[DAT_CurrentBuildingID::instance].x,
                            this->buildings[DAT_CurrentBuildingID::instance].y, damage, 0,
                            this->buildings[DAT_CurrentBuildingID::instance].ifFireThenResponsiblePlayer, FALSE, 0);
                        int const buildingType = this->buildings[DAT_CurrentBuildingID::instance].buildingType;
                        if (buildingType == BT_PARADEGROUND
                            || (buildingType >= BT_CAMPGROUND && buildingType <= BT_PARADEGROUND5)) {
                            --this->buildings[DAT_CurrentBuildingID::instance].currentHealth;
                            if (this->buildings[DAT_CurrentBuildingID::instance].currentHealth < 490) {
                                this->buildings[DAT_CurrentBuildingID::instance].currentHealth = 500;
                                MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::extinguishBuildingFire,
                                    this)(DAT_CurrentBuildingID::instance);
                                this->buildings[DAT_CurrentBuildingID::instance].fireDuration = -1;
                            }
                        }
                    }
                    ++this->buildings[DAT_CurrentBuildingID::instance].fireDuration;
                    MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::spawnRandomFireEffectOnBuilding,
                        this)(DAT_CurrentBuildingID::instance,
                        this->buildings[DAT_CurrentBuildingID::instance].ifFireThenResponsiblePlayer);
                }

                // Siege engines of the AI are removed after a while
                if (this->buildings[DAT_CurrentBuildingID::instance].unknownSiegeTentRelated01 == 2
                    && this->buildings[DAT_CurrentBuildingID::instance].attackWave == 0
                    && (this->buildings[DAT_CurrentBuildingID::instance].buildingType == BT_FIREBALLISTA
                        || this->buildings[DAT_CurrentBuildingID::instance].buildingType == BT_CATAPULT)
                    && DAT_GameSynchronyState::instance.currentPlayerFullIDArray[owner] == -1
                    && DAT_GameSynchronyState::instance.currentAIArray[owner] != 0
                    && this->buildings[DAT_CurrentBuildingID::instance].timeAlive > 2400) {
                    this->buildings[DAT_CurrentBuildingID::instance].logicalState = BLS_REMOVE;
                }
                if (this->buildings[DAT_CurrentBuildingID::instance].cooldownTimer != 0) {
                    --this->buildings[DAT_CurrentBuildingID::instance].cooldownTimer;
                }
                for (int i = 0; i < countof(this->buildings[DAT_CurrentBuildingID::instance].workers); ++i) {
                    this->buildings[DAT_CurrentBuildingID::instance].workers[i] = 0;
                }
            }

            this->field_0x18e024 = 0;
            this->field_0x18e074 = 0;
            this->unknownCountdown01 = countof(this->buildings) - this->structCount;
            if (this->field_0x10 > 0) {
                --this->field_0x10;
            }
        }

    }
}
}
