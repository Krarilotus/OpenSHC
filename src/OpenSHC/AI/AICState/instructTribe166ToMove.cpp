#include "../AICState.func.hpp"

#include "OpenSHC/Game/GameStateStructures.func.hpp"
#include "OpenSHC/Map/Units/TribesState.func.hpp"
#include "OpenSHC/AI/AIType.hpp"
#include "OpenSHC/Map/Units/Behavior/UnitStanceEnum.hpp"
#include "OpenSHC/Map/Units/Instructions/UnitMatchSpeedEnum.hpp"
#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"

#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_TribesState.hpp"

namespace OpenSHC {
namespace AI {

    // FUNCTION: STRONGHOLDCRUSADER 0x004CD7B0
    void AICState::instructTribe166ToMove(int playerID)
    {
        int const aiType = DAT_GameState.playerDataArray[playerID].aiType;
        if (aiType == OpenSHC::AI::AIT_NULL)
            return;
        int const aicIndex = aiType - 1;

        if (DAT_GameState.playerDataArray[playerID].unknownCounter_01 > 0)
            DAT_GameState.playerDataArray[playerID].unknownCounter_01--;
        if (DAT_GameState.playerDataArray[playerID].unknownCounter_01 > 50)
            DAT_GameState.playerDataArray[playerID].unknownCounter_01 = 50;

        int const tribeID = DAT_GameState.playerDataArray[playerID].aiTribeIDs[166];
        BOOLEnum keepEnclosed = MACRO_CALL_MEMBER(
            OpenSHC::Game::GameStateStructures_Func::checkKeepEnclosed, (&DAT_GameState))(playerID);
        if (tribeID == 0)
            return;
        if (DAT_TribesState.tribes[tribeID].uid
            != DAT_GameState.playerDataArray[playerID].aiTribeUIDs[166])
            return;

        if (DAT_TribesState.tribes[tribeID].size
            < DAT_GameState.playerDataArray[playerID].totalTroopsType6 - 5)
            MACRO_CALL_MEMBER(OpenSHC::AI::AICState_Func::addUnitsToTribe166, this)(playerID);

        if (DAT_GameState.playerDataArray[playerID].aiNervousActionsTracker > 0 && !keepEnclosed) {
            MACRO_CALL_MEMBER(OpenSHC::AI::AICState_Func::sendUnitsToKeep, this)(tribeID, playerID);
        } else if (DAT_TribesState.tribes[tribeID].size >= this->aics[aicIndex].SortieUnitRangedMin) {
            if (DAT_GameState.playerDataArray[playerID].someXPosition <= 0
                || DAT_GameState.playerDataArray[playerID].someYPosition <= 0) {
                MACRO_CALL_MEMBER(OpenSHC::AI::AICState_Func::sendUnitsToKeep, this)(tribeID, playerID);
            } else {
                MACRO_CALL_MEMBER(
                    OpenSHC::Map::Units::TribesState_Func::unsetRallyRelatedFlagOnUnits, (&DAT_TribesState))(tribeID);
                MACRO_CALL_MEMBER(OpenSHC::Map::Units::TribesState_Func::giveTribeMoveInstruction,
                    (&DAT_TribesState))(tribeID, DAT_GameState.playerDataArray[playerID].someXPosition,
                    DAT_GameState.playerDataArray[playerID].someYPosition, 0, 0,
                    OpenSHC::Map::Units::Instructions::UMSE_0);
            }
        }
        DAT_TribesState.tribes[tribeID].unitStance = OpenSHC::Map::Units::Behavior::USE_AGGRESSIVE;
    }
}
}
