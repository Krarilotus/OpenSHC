#include "../TroopValueState.func.hpp"

#include "OpenSHC/Map.func.hpp"
#include "OpenSHC/Map/Navigation/PathFindingState.func.hpp"
#include "OpenSHC/Map/Units/TribesState.func.hpp"
#include "OpenSHC/Map/Units/Instructions/UnitMatchSpeedEnum.hpp"
#include "OpenSHC/Map/Units/UnitInstructionType.hpp"

#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_TribesState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"

namespace OpenSHC {
namespace Map {
    namespace Units {

        // FUNCTION: STRONGHOLDCRUSADER 0x0051D510
        void TroopValueState::moveTowardsParticularUnits(int tribeID)
        {
            int const selectedUnitID = DAT_TribesState.tribes[tribeID].selectionTargetUnitID;
            int targetUnitID = MACRO_CALL_MEMBER(
                Map::Navigation::PathFindingState_Func::findDistanceOrThreatLevelToUnitUnk, (&DAT_PathFindingState))(
                DAT_TribesState.tribes[tribeID].owner, DAT_UnitsState.units[selectedUnitID].x,
                DAT_UnitsState.units[selectedUnitID].y, 80);
            if (!targetUnitID) {
                targetUnitID
                    = MACRO_CALL_MEMBER(Map::Navigation::PathFindingState_Func::findDistanceOrThreatLevelToUnitUnk,
                        (&DAT_PathFindingState))(DAT_TribesState.tribes[tribeID].owner,
                        DAT_UnitsState.units[selectedUnitID].x,
                        DAT_UnitsState.units[selectedUnitID].y, 200);
                if (!targetUnitID) {
                    return;
                }
            }
            MACRO_CALL_MEMBER(Map::Units::TribesState_Func::giveTribeAnInstruction, (&DAT_TribesState))(
                tribeID, Map::Units::UIT_NO_INSTRUCTION_OR_MOVEUnk, 0, 0, 0);
            MACRO_CALL_MEMBER(Map::Units::TribesState_Func::giveTribeMoveInstruction, (&DAT_TribesState))(tribeID,
                DAT_UnitsState.units[targetUnitID].x, DAT_UnitsState.units[targetUnitID].y, 0, 0,
                Map::Units::Instructions::UMSE_0);
        }

    }
}
}
