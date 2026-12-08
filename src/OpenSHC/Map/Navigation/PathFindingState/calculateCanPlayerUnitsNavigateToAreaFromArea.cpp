#include "../PathFindingState.func.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"

namespace OpenSHC {
namespace Map {
    namespace Navigation {

        /*
          maybe fromArea is the third argument, and toArea is the second?   decompilerscript: committed: 2025-01-30
          21:57:43.216000
         */
        // FUNCTION: STRONGHOLDCRUSADER 0x004A5320
        int PathFindingState::calculateCanPlayerUnitsNavigateToAreaFromArea(
            int playerID, dword fromArea, dword toArea, int permitClimb)
        {
            int _candidateCount;
            int _readIndex;
            int _reachedCount;
            int _index;
            dword _reachedAreas[200];
            struct {
                int climbIndex;
                int visited;
            } _candidates[200];
            if (fromArea == toArea) {
                return fromArea;
            }
            _reachedCount = 0;
            if (toArea == 0) {
                return 0;
            }
            if (fromArea == 0) {
                return 0;
            }
            this->DAT_Test_likely++;
            _candidateCount = 0;
            _readIndex = 0;
            for (_index = 1; _index < this->maxClimbDataCount; _index++) {
                if (this->climbData[_index].canBeUsed != 1 || this->climbData[_index].isRecognizedByPathfinding == 0) {
                    continue;
                }
                if (this->climbData[_index].type == 1) {
                    if (permitClimb == 0) {
                        continue;
                    }
                } else if (permitClimb == 2) {
                    continue;
                }
                if (playerID != 0
                    && DAT_GameState::instance.mapAndTime.playerTeams[this->climbData[_index].owner]
                        != DAT_GameState::instance.mapAndTime.playerTeams[playerID]
                    && DAT_BuildingsState::instance.buildings[this->climbData[_index].buildingID].field_0x2c6 == 0) {
                    continue;
                }
                _candidates[_candidateCount].visited = 0;
                _candidates[_candidateCount].climbIndex = _index;
                _candidateCount++;
            }
            // first without ladders
            this->field_0xc0 = 0;
            if (_candidateCount > 0) {
                // the seeding passes are do-while loops with the skip as a nested if (measured: as for loops with
                // continue their first return block is laid out inline and the arms are merged)
                int _candidate = 0;
                do {
                    int const _climbIndex = _candidates[_candidate].climbIndex;
                    if (this->climbData[_climbIndex].type != 1) {
                        if (this->climbData[_climbIndex].area == toArea) {
                            if (this->climbData[_climbIndex].wallGroupAreaID == fromArea) {
                                return toArea;
                            }
                            if (this->climbData[_climbIndex].buildingArea == fromArea) {
                                return toArea;
                            }
                            _reachedAreas[_reachedCount] = this->climbData[_climbIndex].wallGroupAreaID;
                            _reachedCount++;
                            _candidates[_candidate].visited = 1;
                            if (this->climbData[_climbIndex].buildingArea > 0) {
                                _reachedAreas[_reachedCount] = this->climbData[_climbIndex].buildingArea;
                                _reachedCount++;
                            }
                        } else if (this->climbData[_climbIndex].wallGroupAreaID == toArea) {
                            if (this->climbData[_climbIndex].area == fromArea) {
                                return toArea;
                            }
                            if (this->climbData[_climbIndex].buildingArea == fromArea) {
                                return toArea;
                            }
                            _reachedAreas[_reachedCount] = this->climbData[_climbIndex].area;
                            _reachedCount++;
                            _candidates[_candidate].visited = 1;
                            if (this->climbData[_climbIndex].buildingArea > 0) {
                                _reachedAreas[_reachedCount] = this->climbData[_climbIndex].buildingArea;
                                _reachedCount++;
                            }
                        } else if (this->climbData[_climbIndex].buildingArea == toArea) {
                            if (this->climbData[_climbIndex].area == fromArea) {
                                return toArea;
                            }
                            if (this->climbData[_climbIndex].wallGroupAreaID == fromArea) {
                                return toArea;
                            }
                            _reachedAreas[_reachedCount] = this->climbData[_climbIndex].area;
                            _reachedCount++;
                            _candidates[_candidate].visited = 1;
                            _reachedAreas[_reachedCount] = this->climbData[_climbIndex].wallGroupAreaID;
                            _reachedCount++;
                        }
                    }
                    _candidate++;
                } while (_candidate < _candidateCount);
                if (_reachedCount > 0) {
                    do {
                        dword const _area = _reachedAreas[_readIndex];
                        _readIndex++;
                        for (int _candidate = 0; _candidate < _candidateCount; _candidate++) {
                            if (_candidates[_candidate].visited == 1) {
                                continue;
                            }
                            int const _climbIndex = _candidates[_candidate].climbIndex;
                            if (this->climbData[_climbIndex].type == 1) {
                                continue;
                            }
                            if (this->climbData[_climbIndex].area == _area) {
                                if (this->climbData[_climbIndex].wallGroupAreaID == fromArea) {
                                    return _area;
                                }
                                if (this->climbData[_climbIndex].buildingArea == fromArea) {
                                    return _area;
                                }
                                _reachedAreas[_reachedCount] = this->climbData[_climbIndex].wallGroupAreaID;
                                _reachedCount++;
                                _candidates[_candidate].visited = 1;
                                if (this->climbData[_climbIndex].buildingArea > 0) {
                                    _reachedAreas[_reachedCount] = this->climbData[_climbIndex].buildingArea;
                                    _reachedCount++;
                                }
                            } else if (this->climbData[_climbIndex].wallGroupAreaID == _area) {
                                if (this->climbData[_climbIndex].area == fromArea) {
                                    return _area;
                                }
                                if (this->climbData[_climbIndex].buildingArea == fromArea) {
                                    return _area;
                                }
                                _reachedAreas[_reachedCount] = this->climbData[_climbIndex].area;
                                _reachedCount++;
                                _candidates[_candidate].visited = 1;
                                if (this->climbData[_climbIndex].buildingArea > 0) {
                                    _reachedAreas[_reachedCount] = this->climbData[_climbIndex].buildingArea;
                                    _reachedCount++;
                                }
                            } else if (this->climbData[_climbIndex].buildingArea == _area) {
                                if (this->climbData[_climbIndex].area == fromArea) {
                                    return _area;
                                }
                                if (this->climbData[_climbIndex].wallGroupAreaID == fromArea) {
                                    return _area;
                                }
                                _reachedAreas[_reachedCount] = this->climbData[_climbIndex].area;
                                _reachedCount++;
                                _candidates[_candidate].visited = 1;
                                _reachedAreas[_reachedCount] = this->climbData[_climbIndex].wallGroupAreaID;
                                _reachedCount++;
                            }
                        }
                    } while (_readIndex < _reachedCount);
                }
            }
            // then with them
            this->field_0xc0 = 1;
            DAT_PathFindingState::instance.field_0x98 = 1;
            int _candidate = 0;
            if (_candidate < _candidateCount) {
                do {
                    int const _climbIndex = _candidates[_candidate].climbIndex;
                    _candidates[_candidate].visited = 0;
                    if (this->climbData[_climbIndex].area == toArea) {
                        if (this->climbData[_climbIndex].wallGroupAreaID == fromArea) {
                            return toArea;
                        }
                        if (this->climbData[_climbIndex].buildingArea == fromArea) {
                            return toArea;
                        }
                        _reachedAreas[_reachedCount] = this->climbData[_climbIndex].wallGroupAreaID;
                        _reachedCount++;
                        _candidates[_candidate].visited = 1;
                        if (this->climbData[_climbIndex].buildingArea > 0) {
                            _reachedAreas[_reachedCount] = this->climbData[_climbIndex].buildingArea;
                            _reachedCount++;
                        }
                    } else if (this->climbData[_climbIndex].wallGroupAreaID == toArea) {
                        if (this->climbData[_climbIndex].area == fromArea) {
                            return toArea;
                        }
                        if (this->climbData[_climbIndex].buildingArea == fromArea) {
                            return toArea;
                        }
                        _reachedAreas[_reachedCount] = this->climbData[_climbIndex].area;
                        _reachedCount++;
                        _candidates[_candidate].visited = 1;
                        if (this->climbData[_climbIndex].buildingArea > 0) {
                            _reachedAreas[_reachedCount] = this->climbData[_climbIndex].buildingArea;
                            _reachedCount++;
                        }
                    } else if (this->climbData[_climbIndex].buildingArea == toArea) {
                        if (this->climbData[_climbIndex].area == fromArea) {
                            return toArea;
                        }
                        if (this->climbData[_climbIndex].wallGroupAreaID == fromArea) {
                            return toArea;
                        }
                        _reachedAreas[_reachedCount] = this->climbData[_climbIndex].area;
                        _reachedCount++;
                        _candidates[_candidate].visited = 1;
                        _reachedAreas[_reachedCount] = this->climbData[_climbIndex].wallGroupAreaID;
                        _reachedCount++;
                    }
                    _candidate++;
                } while (_candidate < _candidateCount);
            }
            while (_readIndex < _reachedCount) {
                dword const _area = _reachedAreas[_readIndex];
                _readIndex++;
                for (int _candidate = 0; _candidate < _candidateCount; _candidate++) {
                    if (_candidates[_candidate].visited == 1) {
                        continue;
                    }
                    int const _climbIndex = _candidates[_candidate].climbIndex;
                    if (this->climbData[_climbIndex].area == _area) {
                        if (this->climbData[_climbIndex].wallGroupAreaID == fromArea) {
                            return _area;
                        }
                        if (this->climbData[_climbIndex].buildingArea == fromArea) {
                            return _area;
                        }
                        _reachedAreas[_reachedCount] = this->climbData[_climbIndex].wallGroupAreaID;
                        _reachedCount++;
                        _candidates[_candidate].visited = 1;
                        if (this->climbData[_climbIndex].buildingArea > 0) {
                            _reachedAreas[_reachedCount] = this->climbData[_climbIndex].buildingArea;
                            _reachedCount++;
                        }
                    } else if (this->climbData[_climbIndex].wallGroupAreaID == _area) {
                        if (this->climbData[_climbIndex].area == fromArea) {
                            return _area;
                        }
                        if (this->climbData[_climbIndex].buildingArea == fromArea) {
                            return _area;
                        }
                        _reachedAreas[_reachedCount] = this->climbData[_climbIndex].area;
                        _reachedCount++;
                        _candidates[_candidate].visited = 1;
                        if (this->climbData[_climbIndex].buildingArea > 0) {
                            _reachedAreas[_reachedCount] = this->climbData[_climbIndex].buildingArea;
                            _reachedCount++;
                        }
                    } else if (this->climbData[_climbIndex].buildingArea == _area) {
                        if (this->climbData[_climbIndex].area == fromArea) {
                            return _area;
                        }
                        if (this->climbData[_climbIndex].wallGroupAreaID == fromArea) {
                            return _area;
                        }
                        _reachedAreas[_reachedCount] = this->climbData[_climbIndex].area;
                        _reachedCount++;
                        _candidates[_candidate].visited = 1;
                        _reachedAreas[_reachedCount] = this->climbData[_climbIndex].wallGroupAreaID;
                        _reachedCount++;
                    }
                }
            }
            DAT_PathFindingState::instance.field_0x98 = 0;
            return 0;
        }

    }
}
}
