#include "../UnitsState.func.hpp"

#include "OpenSHC/Audio/MSS/SoundSystem.func.hpp"
#include "OpenSHC/Audio/SFX/SFXState.func.hpp"
#include "OpenSHC/Map/Navigation/PathFindingState.func.hpp"
#include "OpenSHC/Map/Units/TribesState.func.hpp"
#include "OpenSHC/Synchrony/GameSynchronyState.func.hpp"
#include "OpenSHC/Map/LogicHelpers/Logic1.hpp"
#include "OpenSHC/Map/Units/UnitType.hpp"
#include "OpenSHC/Synchrony/GameCommandType.hpp"
#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"

#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_SFXState.hpp"
#include "OpenSHC/Globals/DAT_SoundSystemState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_TribesState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

namespace OpenSHC {
namespace Map {
    namespace Units {

        using OpenSHC::Map::Units::UnitType;
        using OpenSHC::WindowsHelper::Enums::BOOLEnum;

        // FUNCTION: STRONGHOLDCRUSADER 0x00536E30
        void UnitsState::giveMoveCommand(int tribeID, int x, int y, int patrol, int matchUnitSpeeds)
        {
            DAT_GameSynchronyState.DAT_GameCommandParam1 = x;
            DAT_GameSynchronyState.DAT_GameCommandParam2 = y;
            DAT_GameSynchronyState.DAT_GameCommandParam0 = tribeID;
            DAT_GameSynchronyState.DAT_GameCommandParam3 = patrol;
            DAT_GameSynchronyState.DAT_GameCommandParam4 = matchUnitSpeeds;
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::queueCommand, (&DAT_GameSynchronyState))(
                OpenSHC::Synchrony::GCT_UNITS_MOVE);
            UnitType _mostFrequentUnitType = MACRO_CALL_MEMBER(
                OpenSHC::Map::Units::TribesState_Func::getMajoritySelectedUnitType, (&DAT_TribesState))(tribeID, 0);
            dword _areaAtDestination
                = DAT_TileMapState
                      .PathConnectionLayer[DAT_ViewportRenderState.viewportState.cursorTile];
            uint _blockedAtDestination
                = DAT_TileMapState.LogicLayer[DAT_ViewportRenderState.viewportState.cursorTile]
                & (LogicHelpers::L_WALL_OR_GATEHOUSE | LogicHelpers::L_KEEP_NON_MANOR_HOUSE);
            BOOLEnum _canReachDestination = FALSE;
            int _combatUnitID
                = MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::selectionContainsCombatUnit, this)(1);
            dword _areaAtUnit
                = DAT_TileMapState.PathConnectionLayer[DAT_UnitsState.units[_combatUnitID].tile];
            if ((DAT_TileMapState.LogicLayer[DAT_UnitsState.units[_combatUnitID].tile]
                    & LogicHelpers::L_MOAT)
                != 0) {
                return;
            }
            if (MACRO_CALL_MEMBER(
                    OpenSHC::Map::Navigation::PathFindingState_Func::calculateCanPlayerUnitsNavigateToAreaFromArea,
                    (&DAT_PathFindingState))(DAT_GameSynchronyState.currentPlayerSlotID, _areaAtDestination,
                    _areaAtUnit,
                    MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::canAUnitClimb, (&DAT_UnitsState))())
                != 0) {
                _canReachDestination = TRUE;
            }
            if (MACRO_CALL_MEMBER(
                    OpenSHC::Map::Units::UnitsState_Func::selectionHasMobileAssaultUnits, (&DAT_UnitsState))()) {
                int _destinationY
                    = DAT_ViewportRenderState
                          .tileTranslationMatrix_YComponent[DAT_ViewportRenderState.viewportState.cursorTile];
                int _destinationX = DAT_ViewportRenderState.viewportState.cursorTile
                    - DAT_ViewportRenderState.translationMatrix[_destinationY].addXgetTile;
                // stored in both arms (one store behind an || loses the match)
                if (_blockedAtDestination != 0) {
                    _canReachDestination = FALSE;
                } else if (!MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::
                                                  calculatePathKeepAndWallsGatesNotAllowed,
                               (&DAT_PathFindingState))(DAT_UnitsState.units[_combatUnitID].x,
                               DAT_UnitsState.units[_combatUnitID].y, _destinationX, _destinationY, 100000)) {
                    _canReachDestination = FALSE;
                }
            }
            if (matchUnitSpeeds == 0
                && (_mostFrequentUnitType == OpenSHC::Map::Units::UT_E_ARCHER
                    || _mostFrequentUnitType == OpenSHC::Map::Units::UT_E_XBOW
                    || _mostFrequentUnitType == OpenSHC::Map::Units::UT_S_CATAPULT)) {
                return;
            }
            if (DAT_TribesState.tribes[tribeID].owner
                != DAT_GameSynchronyState.currentPlayerSlotID) {
                return;
            }
            if (_mostFrequentUnitType == OpenSHC::Map::Units::UT_S_MANGONEL) {
                return;
            }
            if (_mostFrequentUnitType == OpenSHC::Map::Units::UT_S_BALLISTA) {
                return;
            }
            if (_mostFrequentUnitType == OpenSHC::Map::Units::UT_S_TREBUCHET) {
                return;
            }
            if (_canReachDestination) {
                MACRO_CALL_MEMBER(OpenSHC::Map::Units::TribesState_Func::playUnitSelectionSound, (&DAT_TribesState))(
                    tribeID);
                if (MACRO_CALL_MEMBER(
                        OpenSHC::Audio::MSS::SoundSystem_Func::shouldSoundXNotBePlaying, (&DAT_SoundSystemState))()) {
                    return;
                }
                if (DAT_UnitsState.units[_combatUnitID].unitType == OpenSHC::Map::Units::UT_E_ENGINEER
                    && DAT_UnitsState.units[_combatUnitID].resourceToDeposit != 0) {
                    return;
                }
                int _leaderUnitID = DAT_TribesState.tribes[tribeID].selectionTargetUnitID;
                int _distanceX = this->units[_leaderUnitID].x - x;
                int _distanceY = this->units[_leaderUnitID].y - y;
                if (_distanceX >= -72 && _distanceX <= 72 && _distanceY >= -72 && _distanceY <= 72) {
                    MACRO_CALL_MEMBER(OpenSHC::Audio::SFX::SFXState_Func::playUnitSpeech, (&DAT_SFXState))(
                        _mostFrequentUnitType, 6);
                } else {
                    MACRO_CALL_MEMBER(OpenSHC::Audio::SFX::SFXState_Func::playUnitSpeech, (&DAT_SFXState))(
                        _mostFrequentUnitType, 10);
                }
                return;
            }
            MACRO_CALL_MEMBER(OpenSHC::Audio::SFX::SFXState_Func::playUnitSpeech, (&DAT_SFXState))(
                _mostFrequentUnitType, 9);
        }

    }
}
}
