#include "../AIVState.func.hpp"

#include "OpenSHC/AI/AICState.func.hpp"
#include "OpenSHC/Audio/SFX/SFXState.func.hpp"
#include "OpenSHC/Game/GameStateStructures.func.hpp"
#include "OpenSHC/Map/Buildings/BuildingsState.func.hpp"
#include "OpenSHC/Map/Units/UnitsState.func.hpp"
#include "OpenSHC/string-literals.hpp"

#include "OpenSHC/Globals/DAT_AICState.hpp"
#include "OpenSHC/Globals/DAT_AIVState.hpp"
#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_SFXState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"

namespace OpenSHC {
namespace AI {

    // FUNCTION: STRONGHOLDCRUSADER 0x004F1860
    void AIVState::updateBuildingsStateAndUpdateAIBuildingDecisions()
    {
        if (DAT_GameSynchronyState.currentGameMode == Game::GM_SOLITARY) {
            return;
        }

        if (DAT_GameState.mapAndTime.startOfDay) {
            this->counter = 0;
            ++this->mapExtraInfo.algBuildingPlacementNudge;
            if (this->mapExtraInfo.algBuildingPlacementNudge >= 31) {
                this->mapExtraInfo.algBuildingPlacementNudge = 0;
            }
            for (int player = 1; player < countof(DAT_GameSynchronyState.currentPlayerFullIDArray);
                ++player) {
                // the original tests the slot ID a third time through an alias of the same element
                int const& fullID = DAT_GameSynchronyState.currentPlayerFullIDArray[player];
                if (DAT_GameSynchronyState.currentPlayerFullIDArray[player] == -1
                    && DAT_GameSynchronyState.currentAIArray[player] == 0
                    && DAT_GameSynchronyState.currentPlayerFullIDArray[player] == fullID) {
                    continue;
                }
                if (MACRO_CALL_MEMBER(Game::GameStateStructures_Func::checkKeepEnclosed, (&DAT_GameState))(player)) {
                    DAT_GameState.playerDataArray[player].keepEnclosementRelatedCountdown = 5;
                    continue;
                }
                // warn the local player when they have broken into an enemy castle
                if (DAT_GameState.playerDataArray[player].keepEnclosementRelatedCountdown > 0
                    && --DAT_GameState.playerDataArray[player].keepEnclosementRelatedCountdown == 0
                    && DAT_GameState.playerDataArray[player].defensesDamagedByPlayer
                        == DAT_GameSynchronyState.currentPlayerSlotID
                    && DAT_GameState.mapAndTime.playerTeams[player]
                        != DAT_GameState.mapAndTime
                            .playerTeams[DAT_GameSynchronyState.currentPlayerSlotID]
                    && DAT_GameCore.genieVoiceActive) {
                    // "Once more unto the breach"
                    MACRO_CALL_MEMBER(Audio::SFX::SFXState_Func::playWAVSFX, (&DAT_SFXState))(
                        s_Genie_35_wav_005ab8b8);
                }
            }
        }

        if (DAT_GameState.mapAndTime.monthChanged) {
            MACRO_CALL_MEMBER(Map::Buildings::BuildingsState_Func::recomputePlayerDataStocksBasedOnStorageBuildings,
                (&DAT_BuildingsState))();
        }
        MACRO_CALL_MEMBER(AICState_Func::updateAIBehaviour, (&DAT_AICState))();
        if (DAT_GameState.mapAndTime.weekChanged) {
            MACRO_CALL_MEMBER(Map::Buildings::BuildingsState_Func::updatePathLinkageTileMap, (&DAT_BuildingsState))(
                2);
            for (int player = 1; player < countof(DAT_GameSynchronyState.currentPlayerFullIDArray);
                ++player) {
                if (DAT_GameSynchronyState.currentPlayerFullIDArray[player] == -1
                    && DAT_GameSynchronyState.currentAIArray[player] != 0
                    && DAT_GameState.playerDataArray[player].playerDeathRelated == 0
                    && DAT_GameState.playerDataArray[player].lordKilledByPlayerID == 0
                    && DAT_GameState.playerDataArray[player].someCount31 == 0) {
                    MACRO_CALL_MEMBER(Map::Buildings::BuildingsState_Func::updateHeatmapBasedOnBuildingAccessibility,
                        (&DAT_BuildingsState))(player);
                    MACRO_CALL_MEMBER(Map::Units::UnitsState_Func::makeUnitsDisappearThatCannotReachTheKeep,
                        (&DAT_UnitsState))(player);
                }
            }
            MACRO_CALL_MEMBER(Map::Buildings::BuildingsState_Func::updatePathLinkageTileMap, (&DAT_BuildingsState))(
                0);
        }

        // each AI player decides on its own tick of the day
        for (int player = 1; player < countof(DAT_GameSynchronyState.currentPlayerFullIDArray); ++player) {
            if (DAT_GameSynchronyState.currentPlayerFullIDArray[player] == -1
                && DAT_GameSynchronyState.currentAIArray[player] != 0
                && DAT_GameState.playerDataArray[player].playerDeathRelated == 0
                && DAT_GameState.playerDataArray[player].lordKilledByPlayerID == 0
                && DAT_GameState.mapAndTime.dayTicks == player) {
                MACRO_CALL_MEMBER(AIVState_Func::aiDecideOnNewBuildings, this)(player);
                MACRO_CALL_MEMBER(AICState_Func::planToBuyWhenLowOnResourceAndSnoozeBuildings, (&DAT_AICState))(
                    player);
            }
        }
        if (DAT_GameState.mapAndTime.dayTicks == 8) {
            MACRO_CALL_MEMBER(
                Map::Buildings::BuildingsState_Func::applySnoozedStateBasedOnPlayerData, (&DAT_BuildingsState))();
        }
        if (DAT_GameState.mapAndTime.monthTicks == 10) {
            MACRO_CALL_MEMBER(AIVState_Func::recomputeHeatmaps, (&DAT_AIVState))(0);
        }
    }

}
}
