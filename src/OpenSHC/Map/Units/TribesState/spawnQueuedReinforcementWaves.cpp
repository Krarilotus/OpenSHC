#include "../../../Map.func.hpp"

#include "OpenSHC/Map/Units/TribesState.func.hpp"
#include "OpenSHC/AI/Siege/SiegeUnitCounts.hpp"
#include "OpenSHC/AI/Tribes/AITribeType.hpp"
#include "OpenSHC/Game/GameMode.hpp"
#include "OpenSHC/Game/GameMode2.hpp"
#include "OpenSHC/Game/Player/Enums/BuildingEntryInfoEnum.hpp"
#include "OpenSHC/Game/TrailType.hpp"
#include "OpenSHC/Map/Units/UnitType.hpp"
#include "OpenSHC/Map/Units/UnitTypeInt.hpp"
#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"

#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_MapPropertiesState.hpp"
#include "OpenSHC/Globals/DAT_SH1_SiegeAdvancedMode.hpp"
#include "OpenSHC/Globals/DAT_TribesState.hpp"

namespace OpenSHC {
namespace Map {
    namespace Units {

        using AI::Siege::SiegeUnitCounts;
        using AI::Tribes::AITribeType;
        using Game::GameMode;
        using Game::GameMode2;
        using Game::TrailType;
        using Map::Units::UnitType;
        using Map::Units::UnitTypeInt;
        using WindowsHelper::Enums::BOOLEnum;

        // FUNCTION: STRONGHOLDCRUSADER 0x00527440
        void TribesState::spawnQueuedReinforcementWaves()
        {
            AITribeType _tribeType = (AITribeType)0;
            BOOLEnum _skirmishWaveSpawned = FALSE;
            UnitTypeInt _unitType = ((UnitType)0);
            int _destinationIndexTracker = 0;
            BOOLEnum _solitaryWaveSpawned = FALSE;
            // The twenty per-unit-type counts of the siege wave, SiegeUnitCounts read as an array.
            int* const _siegeCounts = &DAT_GameState::instance.mapAndTime.siegeInformation.archers;
            if (DAT_GameCore::instance.gameMode_2 != Game::GM_EDITOR
                && DAT_GameCore::instance.gameMode_2 != Game::GM_SIEGE_THAT
                && (DAT_GameSynchronyState::instance.currentGameMode != Game::GM_SOLITARY
                    || (((DAT_GameCore::instance.gameMode_2 == Game::GM_BUILDERUnk
                             || (DAT_GameCore::instance.gameMode_2 == Game::GM_CRUSADER_TUTORIAL))
                        || (0 < DAT_GameState::instance
                                .playerDataArray[DAT_GameSynchronyState::instance.currentPlayerSlotID]
                                .buildingEntryInfos[Game::Player::Enums::BEIE_KEEP]
                                .id))))
                && 0 <= DAT_GameState::instance.mapAndTime.countUpTo201) {
                MACRO_CALL_MEMBER(Map::Units::TribesState_Func::updateTribeUnitAssignments, this)();
                if (DAT_GameCore::instance.gameMode_2 == Game::GM_BUILDERUnk
                    || DAT_GameCore::instance.gameMode_2 == Game::GM_CRUSADER_TUTORIAL) {
                    // Castle builder and tutorial: the whole wave at once, scaled by difficulty.
                    for (int _slot = 0; _slot < 20; ++_slot) {
                        int _percent = 100;
                        switch (DAT_GameState::instance.mapAndTime.difficulty) {
                        case 0:
                            if (DAT_GameSynchronyState::instance.currentPlayerSlotID == 1) {
                                _percent = 67;
                            } else if (!DAT_SH1_SiegeAdvancedMode::instance) {
                                _percent = 167;
                            }
                            break;
                        case 2:
                            if (DAT_GameSynchronyState::instance.currentPlayerSlotID == 1) {
                                _percent = 133;
                            } else if (!DAT_SH1_SiegeAdvancedMode::instance) {
                                _percent = 75;
                            }
                            break;
                        case 3:
                            if (DAT_GameSynchronyState::instance.currentPlayerSlotID == 1) {
                                _percent = 167;
                            } else if (!DAT_SH1_SiegeAdvancedMode::instance) {
                                _percent = 50;
                            }
                            break;
                        }
                        _siegeCounts[_slot] = (_siegeCounts[_slot] * _percent) / 100;
                    }
                    for (int _slot = 0; _slot < 20; ++_slot) {
                        if (_siegeCounts[_slot] != 0) {
                            switch (_slot) {
                            case 0:
                                _tribeType = AI::Tribes::AITT_ARCHERS;
                                _unitType = Map::Units::UT_E_ARCHER;
                                break;
                            case 1:
                                _tribeType = AI::Tribes::AITT_CROSSBOWMEN;
                                _unitType = Map::Units::UT_E_XBOW;
                                break;
                            case 2:
                                _tribeType = AI::Tribes::AITT_SPEARMEN;
                                _unitType = Map::Units::UT_E_SPEAR;
                                break;
                            case 3:
                                _tribeType = AI::Tribes::AITT_PIKEMEN;
                                _unitType = Map::Units::UT_E_PIKE;
                                break;
                            case 4:
                                _tribeType = AI::Tribes::AITT_MACEMEN;
                                _unitType = Map::Units::UT_E_MACE;
                                break;
                            case 5:
                                _tribeType = AI::Tribes::AITT_SWORDSMEN;
                                _unitType = Map::Units::UT_E_SWORD;
                                break;
                            case 6:
                                _tribeType = AI::Tribes::AITT_KNIGHTS;
                                _unitType = Map::Units::UT_E_KNIGHT;
                                break;
                            case 7:
                                _tribeType = AI::Tribes::AITT_LADDERMEN;
                                _unitType = Map::Units::UT_E_LADDER;
                                break;
                            case 8:
                                _tribeType = AI::Tribes::AITT_ENGINEERS;
                                _unitType = Map::Units::UT_E_ENGINEER;
                                break;
                            case 9:
                                _tribeType = AI::Tribes::AITT_HOPS_FARMER_UNK;
                                _unitType = Map::Units::UT_E_MONK;
                                break;
                            case 10:
                                _tribeType = AI::Tribes::AITT_ARAB_ARCHER;
                                _unitType = Map::Units::UT_A_ARCHER;
                                break;
                            case 11:
                                _tribeType = AI::Tribes::AITT_ARAB_SLAVE;
                                _unitType = Map::Units::UT_A_SLAVE;
                                break;
                            case 12:
                                _tribeType = AI::Tribes::AITT_ARAB_SLINGER;
                                _unitType = Map::Units::UT_A_SLINGER;
                                break;
                            case 13:
                                _tribeType = AI::Tribes::AITT_ARAB_ASSASSIN;
                                _unitType = Map::Units::UT_A_ASSASSIN;
                                break;
                            case 14:
                                _tribeType = AI::Tribes::AITT_ARAB_HORSE_ARCHER;
                                _unitType = Map::Units::UT_A_HARCHER;
                                break;
                            case 15:
                                _tribeType = AI::Tribes::AITT_ARAB_SWORDSMAN;
                                _unitType = Map::Units::UT_A_SWORDSMAN;
                                break;
                            case 16:
                                _tribeType = AI::Tribes::AITT_ARAB_FIRETHROWER;
                                _unitType = Map::Units::UT_A_FIRETHROWER;
                                break;
                            case 17:
                                _tribeType = AI::Tribes::AITT_FIRE_BALLISTA;
                                _unitType = Map::Units::UT_S_FBALLISTA;
                            }
                            while (_siegeCounts[_slot] != 0) {
                                int _unitCount = _siegeCounts[_slot];
                                if (9 < _unitCount) {
                                    _unitCount = 9;
                                }
                                _siegeCounts[_slot] -= _unitCount;
                                int _destinationIndex = _destinationIndexTracker;
                                if (39 < _destinationIndexTracker) {
                                    _destinationIndex = 0;
                                }
                                int const _tribeID = MACRO_CALL_MEMBER(
                                    Map::Units::TribesState_Func::createTribeWithSpawnedUnit,
                                    &DAT_TribesState::instance)(_destinationIndexTracker++, _tribeType,
                                    DAT_GameState::instance.mapAndTime.unitMoveDestinationXYPairs[0][_destinationIndex]
                                        .x,
                                    DAT_GameState::instance.mapAndTime.unitMoveDestinationXYPairs[0][_destinationIndex]
                                        .y,
                                    2, (UnitType)((int)(_unitType)), _unitCount);
                                DAT_TribesState::instance.tribes[_tribeID].unknownAttackRelatedUpdateCounter = 0x32;
                            }
                        }
                    }
                    int _tunnelers = DAT_MapPropertiesState::instance.SEC_Section1067.tunnelersCount;
                    while (_tunnelers) {
                        int _unitCount = _tunnelers;
                        if (9 < _tunnelers) {
                            _unitCount = 9;
                        }
                        _tunnelers = _tunnelers - _unitCount;
                        int _destinationIndex = _destinationIndexTracker;
                        if (39 < _destinationIndexTracker) {
                            _destinationIndex = 0;
                        }
                        int const _tribeID = MACRO_CALL_MEMBER(Map::Units::TribesState_Func::createTribeWithSpawnedUnit,
                            &DAT_TribesState::instance)(_destinationIndexTracker++, AI::Tribes::AITT_TUNNELERS,
                            DAT_GameState::instance.mapAndTime.unitMoveDestinationXYPairs[0][_destinationIndex].x,
                            DAT_GameState::instance.mapAndTime.unitMoveDestinationXYPairs[0][_destinationIndex].y, 2,
                            Map::Units::UT_TUNNELER, _unitCount);
                        DAT_TribesState::instance.tribes[_tribeID].unknownAttackRelatedUpdateCounter = 0x32;
                    }
                    DAT_GameState::instance.mapAndTime.countUpTo201 = -1;
                } else if (DAT_GameSynchronyState::instance.currentGameMode == Game::GM_SOLITARY) {
                    // Siege (solitary): one european and one arabian unit type per interval, for every attacker.
                    DAT_GameState::instance.mapAndTime.countUpTo201
                        = DAT_GameState::instance.mapAndTime.countUpTo201 + 1;
                    if (200 < DAT_GameState::instance.mapAndTime.countUpTo201) {
                        DAT_GameState::instance.mapAndTime.countUpTo201 = 0;
                        for (int _slot = 0; _slot < 10; ++_slot) {
                            if (_slot == 7) {
                                _slot = 8;
                            }
                            if (_siegeCounts[_slot] != 0) {
                                switch (_slot) {
                                case 0:
                                    _tribeType = AI::Tribes::AITT_ARCHERS;
                                    _unitType = Map::Units::UT_E_ARCHER;
                                    break;
                                case 1:
                                    _tribeType = AI::Tribes::AITT_CROSSBOWMEN;
                                    _unitType = Map::Units::UT_E_XBOW;
                                    break;
                                case 2:
                                    _tribeType = AI::Tribes::AITT_SPEARMEN;
                                    _unitType = Map::Units::UT_E_SPEAR;
                                    break;
                                case 3:
                                    _tribeType = AI::Tribes::AITT_PIKEMEN;
                                    _unitType = Map::Units::UT_E_PIKE;
                                    break;
                                case 4:
                                    _tribeType = AI::Tribes::AITT_MACEMEN;
                                    _unitType = Map::Units::UT_E_MACE;
                                    break;
                                case 5:
                                    _tribeType = AI::Tribes::AITT_SWORDSMEN;
                                    _unitType = Map::Units::UT_E_SWORD;
                                    break;
                                case 6:
                                    _tribeType = AI::Tribes::AITT_KNIGHTS;
                                    _unitType = Map::Units::UT_E_KNIGHT;
                                    break;
                                case 8:
                                    _tribeType = AI::Tribes::AITT_ENGINEERS;
                                    _unitType = Map::Units::UT_E_ENGINEER;
                                    break;
                                case 9:
                                    _tribeType = AI::Tribes::AITT_HOPS_FARMER_UNK;
                                    _unitType = Map::Units::UT_E_MONK;
                                }
                                int _unitCount = _siegeCounts[_slot];
                                if (9 < _unitCount) {
                                    _unitCount = 9;
                                }
                                _siegeCounts[_slot] -= _unitCount;
                                for (int _playerID = 1; _playerID < 9; ++_playerID) {
                                    if (DAT_GameSynchronyState::instance.currentPlayerFullIDArray[_playerID] != -1
                                        || DAT_GameSynchronyState::instance.currentAIArray[_playerID] != 0) {
                                        int const _tribeID
                                            = MACRO_CALL_MEMBER(Map::Units::TribesState_Func::spawnUnitsIntoNewTribe,
                                                &DAT_TribesState::instance)(_destinationIndexTracker++, _tribeType,
                                                DAT_GameState::instance.playerDataArray[_playerID]
                                                    .buildingEntryInfos[Game::Player::Enums::BEIE_CAMPGROUND]
                                                    .xEntry,
                                                DAT_GameState::instance.playerDataArray[_playerID]
                                                    .buildingEntryInfos[Game::Player::Enums::BEIE_CAMPGROUND]
                                                    .yEntry,
                                                _playerID, (UnitType)((int)(_unitType)), ((UnitType)0), _unitCount, 0);
                                        DAT_TribesState::instance.tribes[_tribeID].unknownAttackRelatedUpdateCounter
                                            = 0x32;
                                        _solitaryWaveSpawned = TRUE;
                                    }
                                }
                                break;
                            }
                        }
                        for (int _slot = 10; _slot < 20; ++_slot) {
                            if (_siegeCounts[_slot] != 0) {
                                switch (_slot) {
                                case 10:
                                    _tribeType = AI::Tribes::AITT_ARAB_ARCHER;
                                    _unitType = Map::Units::UT_A_ARCHER;
                                    break;
                                case 11:
                                    _tribeType = AI::Tribes::AITT_ARAB_SLAVE;
                                    _unitType = Map::Units::UT_A_SLAVE;
                                    break;
                                case 12:
                                    _tribeType = AI::Tribes::AITT_ARAB_SLINGER;
                                    _unitType = Map::Units::UT_A_SLINGER;
                                    break;
                                case 13:
                                    _tribeType = AI::Tribes::AITT_ARAB_ASSASSIN;
                                    _unitType = Map::Units::UT_A_ASSASSIN;
                                    break;
                                case 14:
                                    _tribeType = AI::Tribes::AITT_ARAB_HORSE_ARCHER;
                                    _unitType = Map::Units::UT_A_HARCHER;
                                    break;
                                case 15:
                                    _tribeType = AI::Tribes::AITT_ARAB_SWORDSMAN;
                                    _unitType = Map::Units::UT_A_SWORDSMAN;
                                    break;
                                case 16:
                                    _tribeType = AI::Tribes::AITT_ARAB_FIRETHROWER;
                                    _unitType = Map::Units::UT_A_FIRETHROWER;
                                    break;
                                case 17:
                                    _tribeType = AI::Tribes::AITT_FIRE_BALLISTA;
                                    _unitType = Map::Units::UT_S_FBALLISTA;
                                }
                                int _unitCount = _siegeCounts[_slot];
                                if (9 < _unitCount) {
                                    _unitCount = 9;
                                }
                                _siegeCounts[_slot] -= _unitCount;
                                for (int _playerID = 1; _playerID < 9; ++_playerID) {
                                    if (DAT_GameSynchronyState::instance.currentPlayerFullIDArray[_playerID] != -1
                                        || DAT_GameSynchronyState::instance.currentAIArray[_playerID] != 0) {
                                        int const _tribeID
                                            = MACRO_CALL_MEMBER(Map::Units::TribesState_Func::spawnUnitsIntoNewTribe,
                                                &DAT_TribesState::instance)(_destinationIndexTracker++, _tribeType,
                                                DAT_GameState::instance.playerDataArray[_playerID]
                                                    .buildingEntryInfos[Game::Player::Enums::BEIE_CAMPGROUND]
                                                    .xEntry,
                                                DAT_GameState::instance.playerDataArray[_playerID]
                                                    .buildingEntryInfos[Game::Player::Enums::BEIE_CAMPGROUND]
                                                    .yEntry,
                                                _playerID, (UnitType)((int)(_unitType)), ((UnitType)0), _unitCount, 0);
                                        DAT_TribesState::instance.tribes[_tribeID].unknownAttackRelatedUpdateCounter
                                            = 0x32;
                                        _solitaryWaveSpawned = TRUE;
                                    }
                                }
                                break;
                            }
                        }
                        if (!_solitaryWaveSpawned) {
                            DAT_GameState::instance.mapAndTime.countUpTo201 = -1;
                        }
                    }
                } else if (DAT_GameSynchronyState::instance.currentGameMode == Game::GM_SKIRMISH_SINGLE_PLAYER
                    || !DAT_GameState::instance.mapAndTime.skirmishNoRushTicks) {
                    // Skirmish and multiplayer: one wave per player and interval.
                    DAT_GameState::instance.mapAndTime.countUpTo201
                        = DAT_GameState::instance.mapAndTime.countUpTo201 + 1;
                    int _interval = 200;
                    if (DAT_GameCore::instance.gameMode_2 == Game::GM_SKIRMISH_AND_MULTIPLAYER
                        && DAT_GameCore::instance.isSkirmishTrail == TRUE
                        && DAT_GameCore::instance.currentTrailType == Game::TT_EXTREME) {
                        _interval = 50;
                    }
                    if (_interval < DAT_GameState::instance.mapAndTime.countUpTo201) {
                        DAT_GameState::instance.mapAndTime.countUpTo201 = 0;
                        for (int _playerID = 1; _playerID < 9; ++_playerID) {
                            if (DAT_GameSynchronyState::instance.currentPlayerFullIDArray[_playerID] != -1
                                || DAT_GameSynchronyState::instance.currentAIArray[_playerID] != 0) {
                                for (int _slot = 0; _slot < 20; ++_slot) {
                                    if (_slot == 7) {
                                        _slot = 8;
                                    }
                                    if (DAT_GameState::instance.mapAndTime.startingTroops[_playerID - 1][_slot] != 0) {
                                        switch (_slot) {
                                        case 0:
                                            _tribeType = AI::Tribes::AITT_ARCHERS;
                                            _unitType = Map::Units::UT_E_ARCHER;
                                            break;
                                        case 1:
                                            _tribeType = AI::Tribes::AITT_CROSSBOWMEN;
                                            _unitType = Map::Units::UT_E_XBOW;
                                            break;
                                        case 2:
                                            _tribeType = AI::Tribes::AITT_SPEARMEN;
                                            _unitType = Map::Units::UT_E_SPEAR;
                                            break;
                                        case 3:
                                            _tribeType = AI::Tribes::AITT_PIKEMEN;
                                            _unitType = Map::Units::UT_E_PIKE;
                                            break;
                                        case 4:
                                            _tribeType = AI::Tribes::AITT_MACEMEN;
                                            _unitType = Map::Units::UT_E_MACE;
                                            break;
                                        case 5:
                                            _tribeType = AI::Tribes::AITT_SWORDSMEN;
                                            _unitType = Map::Units::UT_E_SWORD;
                                            break;
                                        case 6:
                                            _tribeType = AI::Tribes::AITT_KNIGHTS;
                                            _unitType = Map::Units::UT_E_KNIGHT;
                                            break;
                                        /*
                                          No case 7: entry 7 of this switch's table, 0x527bec, is the merge point
                                          0x5278a6, and the slot is never 7 here.
                                         */
                                        case 8:
                                            _tribeType = AI::Tribes::AITT_ENGINEERS;
                                            _unitType = Map::Units::UT_E_ENGINEER;
                                            break;
                                        case 9:
                                            _tribeType = AI::Tribes::AITT_HOPS_FARMER_UNK;
                                            _unitType = Map::Units::UT_E_MONK;
                                            break;
                                        case 10:
                                            _tribeType = AI::Tribes::AITT_ARAB_ARCHER;
                                            _unitType = Map::Units::UT_A_ARCHER;
                                            break;
                                        case 11:
                                            _tribeType = AI::Tribes::AITT_ARAB_SLAVE;
                                            _unitType = Map::Units::UT_A_SLAVE;
                                            break;
                                        case 12:
                                            _tribeType = AI::Tribes::AITT_ARAB_SLINGER;
                                            _unitType = Map::Units::UT_A_SLINGER;
                                            break;
                                        case 13:
                                            _tribeType = AI::Tribes::AITT_ARAB_ASSASSIN;
                                            _unitType = Map::Units::UT_A_ASSASSIN;
                                            break;
                                        case 14:
                                            _tribeType = AI::Tribes::AITT_ARAB_HORSE_ARCHER;
                                            _unitType = Map::Units::UT_A_HARCHER;
                                            break;
                                        case 15:
                                            _tribeType = AI::Tribes::AITT_ARAB_SWORDSMAN;
                                            _unitType = Map::Units::UT_A_SWORDSMAN;
                                            break;
                                        case 16:
                                            _tribeType = AI::Tribes::AITT_ARAB_FIRETHROWER;
                                            _unitType = Map::Units::UT_A_FIRETHROWER;
                                            break;
                                        case 17:
                                            _tribeType = AI::Tribes::AITT_FIRE_BALLISTA;
                                            _unitType = Map::Units::UT_S_FBALLISTA;
                                        }
                                        int _unitCount
                                            = DAT_GameState::instance.mapAndTime.startingTroops[_playerID - 1][_slot];
                                        if (9 < _unitCount) {
                                            _unitCount = 9;
                                        }
                                        DAT_GameState::instance.mapAndTime.startingTroops[_playerID - 1][_slot]
                                            -= _unitCount;
                                        int const _tribeID
                                            = MACRO_CALL_MEMBER(Map::Units::TribesState_Func::spawnUnitsIntoNewTribe,
                                                &DAT_TribesState::instance)(_destinationIndexTracker++, _tribeType,
                                                DAT_GameState::instance.playerDataArray[_playerID]
                                                    .buildingEntryInfos[Game::Player::Enums::BEIE_CAMPGROUND]
                                                    .xEntry,
                                                DAT_GameState::instance.playerDataArray[_playerID]
                                                    .buildingEntryInfos[Game::Player::Enums::BEIE_CAMPGROUND]
                                                    .yEntry,
                                                _playerID, (UnitType)((int)(_unitType)), ((UnitType)0), _unitCount, 0);
                                        DAT_TribesState::instance.tribes[_tribeID].unknownAttackRelatedUpdateCounter
                                            = 0x32;
                                        _skirmishWaveSpawned = TRUE;
                                        break;
                                    }
                                }
                            }
                        }
                        if (!_skirmishWaveSpawned) {
                            DAT_GameState::instance.mapAndTime.countUpTo201 = -1;
                        }
                    }
                }
            }
        }

    }
}
}
