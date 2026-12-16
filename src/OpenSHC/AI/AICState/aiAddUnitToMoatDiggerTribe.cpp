#include "../AICState.func.hpp"

#include "OpenSHC/Map/Units/TribesState.func.hpp"
#include "OpenSHC/Map/Units/Behavior/UnitStanceEnum.hpp"

#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_TribesState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"

namespace OpenSHC {
namespace AI {

    // FUNCTION: STRONGHOLDCRUSADER 0x004CC840
    void AICState::aiAddUnitToMoatDiggerTribe(int unitID)
    {
        int owner = DAT_UnitsState.units[unitID].owner;
        DAT_UnitsState.units[unitID].aiUnitBehaviourType = 5;
        int tribeID = DAT_GameState.playerDataArray[owner].aiTribeIDs[10];
        if (tribeID == 0
            || DAT_TribesState.tribes[tribeID].uid
                != DAT_GameState.playerDataArray[owner].aiTribeUIDs[10]) {
            tribeID
                = MACRO_CALL_MEMBER(Map::Units::TribesState_Func::createTribeForPlayer, (&DAT_TribesState))(owner);
            DAT_GameState.playerDataArray[owner].aiTribeIDs[10] = tribeID;
            DAT_GameState.playerDataArray[owner].aiTribeUIDs[10]
                = DAT_TribesState.tribes[tribeID].uid;
        }
        MACRO_CALL_MEMBER(Map::Units::TribesState_Func::addUnitToTribe, (&DAT_TribesState))(unitID, tribeID);
        DAT_TribesState.tribes[tribeID].unitStance = Map::Units::Behavior::USE_DEFENSIVE;
    }
}
}
