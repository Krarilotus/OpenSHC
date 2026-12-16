#include "../AICState.func.hpp"

#include "OpenSHC/Map/TileMapState.func.hpp"
#include "OpenSHC/Map/Units/TribesState.func.hpp"
#include "OpenSHC/Map/Units/Behavior/UnitStanceEnum.hpp"
#include "OpenSHC/Map/Units/UnitInstructionType.hpp"

#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_TribesState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"

namespace OpenSHC {
namespace AI {

    // FUNCTION: STRONGHOLDCRUSADER 0x004CD160
    void AICState::digNearestMoat(int playerID)
    {
        int tribeID = DAT_GameState.playerDataArray[playerID].aiTribeIDs[10];
        if (tribeID == 0)
            return;
        if (DAT_TribesState.tribes[tribeID].uid
            != DAT_GameState.playerDataArray[playerID].aiTribeUIDs[10])
            return;
        if (DAT_TribesState.tribes[tribeID].size <= 0)
            return;
        if (DAT_TribesState.tribes[tribeID].percentageSomething > 80)
            return;

        if (MACRO_CALL_MEMBER(Map::TileMapState_Func::countUnfinishedMoatTilesForPlayer, (&DAT_TileMapState))(
                playerID)
            <= 0) {
            MACRO_CALL_MEMBER(AICState_Func::sendUnitsToKeep, this)(tribeID, playerID);
            return;
        }

        int targetUnitID = DAT_TribesState.tribes[tribeID].selectionTargetUnitID;
        int tile = MACRO_CALL_MEMBER(Map::TileMapState_Func::findNearestFriendlyMoatTileForDigging,
            (&DAT_TileMapState))(playerID, targetUnitID, 1);
        if (tile <= -1)
            return;

        MACRO_CALL_MEMBER(Map::TileMapState_Func::setXYBasedOnMoatID, (&DAT_TileMapState))(
            tile, 1, DAT_UnitsState.units[targetUnitID].x, DAT_UnitsState.units[targetUnitID].y);
        if (MACRO_CALL_MEMBER(Map::Units::TribesState_Func::updateTribeRallyFlags, (&DAT_TribesState))(tribeID) != 0)
            return;

        MACRO_CALL_MEMBER(Map::Units::TribesState_Func::giveTribeAnInstruction, (&DAT_TribesState))(tribeID,
            Map::Units::UIT_DIG_MOAT, DAT_TileMapState.ALG_MoatXResult,
            DAT_TileMapState.ALG_MoatYResult, 0);
        DAT_TribesState.tribes[tribeID].unitStance = Map::Units::Behavior::USE_STAND_GROUND;
    }
}
}
