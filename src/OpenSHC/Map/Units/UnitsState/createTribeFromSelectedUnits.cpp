#include "../UnitsState.func.hpp"

#include "OpenSHC/IO/LowLevelMemory.func.hpp"
#include "OpenSHC/Map/Units/TribesState.func.hpp"
#include "OpenSHC/Synchrony/GameSynchronyState.func.hpp"
#include "OpenSHC/Map/Units/UnitLogicState.hpp"
#include "OpenSHC/Synchrony/GameCommandType.hpp"

#include "OpenSHC/Globals/DAT_CurrentUnitSlotID.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_LowLevelMemory.hpp"
#include "OpenSHC/Globals/DAT_TribesState.hpp"

namespace OpenSHC {
namespace Map {
    namespace Units {

        // FUNCTION: STRONGHOLDCRUSADER 0x00535B00
        int UnitsState::createTribeFromSelectedUnits()
        {
            int _selectedCount = 0;
            MACRO_CALL_MEMBER(OpenSHC::IO::LowLevelMemory_Func::fillMemory_ByteValue, (&DAT_LowLevelMemory))(
                sizeof(this->selectedUnitsBitFlags), 0, this->selectedUnitsBitFlags);
            for (DAT_CurrentUnitSlotID = 1; DAT_CurrentUnitSlotID < this->maxUnitCount;
                ++DAT_CurrentUnitSlotID) {
                if (this->units[DAT_CurrentUnitSlotID].logicalState == OpenSHC::Map::Units::ULS_NORMAL
                    && !this->units[DAT_CurrentUnitSlotID].dying
                    && this->units[DAT_CurrentUnitSlotID].owner
                        == DAT_GameSynchronyState.currentPlayerSlotID
                    && this->units[DAT_CurrentUnitSlotID].isSelected) {
                    MACRO_CALL_MEMBER(OpenSHC::Map::Units::TribesState_Func::addUnitToSelected, (&DAT_TribesState))(
                        DAT_CurrentUnitSlotID);
                    ++_selectedCount;
                }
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
