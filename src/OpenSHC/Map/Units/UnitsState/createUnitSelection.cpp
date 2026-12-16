#include "../UnitsState.func.hpp"

#include "OpenSHC/IO/LowLevelMemory.func.hpp"
#include "OpenSHC/Map/Units/TribesState.func.hpp"
#include "OpenSHC/Synchrony/GameSynchronyState.func.hpp"
#include "OpenSHC/Game/GameMode.hpp"
#include "OpenSHC/Map/Units/UnitLogicState.hpp"
#include "OpenSHC/Synchrony/GameCommandType.hpp"

#include "OpenSHC/Globals/DAT_CurrentUnitSlotID.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_LowLevelMemory.hpp"
#include "OpenSHC/Globals/DAT_TribesState.hpp"

namespace OpenSHC {
namespace Map {
    namespace Units {

        // FUNCTION: STRONGHOLDCRUSADER 0x00535A30
        int UnitsState::createUnitSelection()
        {
            /* clear selected units */
            int _selectedCount = 0;
            MACRO_CALL_MEMBER(OpenSHC::IO::LowLevelMemory_Func::fillMemory_ByteValue, (&DAT_LowLevelMemory))(
                sizeof(this->selectedUnitsBitFlags), 0, this->selectedUnitsBitFlags);
            for (DAT_CurrentUnitSlotID = 1; DAT_CurrentUnitSlotID < this->maxUnitCount;
                ++DAT_CurrentUnitSlotID) {
                if (this->units[DAT_CurrentUnitSlotID].logicalState != OpenSHC::Map::Units::ULS_NORMAL) {
                    continue;
                }
                if (this->units[DAT_CurrentUnitSlotID].dying) {
                    continue;
                }
                if (this->units[DAT_CurrentUnitSlotID].owner
                    != DAT_GameSynchronyState.currentPlayerSlotID) {
                    continue;
                }
                if (!this->units[DAT_CurrentUnitSlotID].isSelected) {
                    continue;
                }
                if (this->units[DAT_CurrentUnitSlotID].ifSelectedThenPlayerID
                        == DAT_GameSynchronyState.currentPlayerSlotID
                    && DAT_GameSynchronyState.currentGameMode == OpenSHC::Game::GM_SOLITARY) {
                    continue;
                }
                MACRO_CALL_MEMBER(OpenSHC::Map::Units::TribesState_Func::addUnitToSelected, (&DAT_TribesState))(
                    DAT_CurrentUnitSlotID);
                ++_selectedCount;
            }
            if (_selectedCount == 0) {
                return 0;
            }
            int const tribeID = MACRO_CALL_MEMBER(OpenSHC::Map::Units::TribesState_Func::getAvailableTribeID,
                (&DAT_TribesState))(DAT_GameSynchronyState.currentPlayerSlotID);
            DAT_GameSynchronyState.DAT_GameCommandParam0 = tribeID;
            DAT_TribesState.DAT_CurrentTribeID = tribeID;
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::queueCommand, (&DAT_GameSynchronyState))(
                OpenSHC::Synchrony::GCT_UNITS_SELECT);
            return _selectedCount;
        }

    }
}
}
