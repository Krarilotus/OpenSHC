#include "../AICState.func.hpp"

#include "OpenSHC/Game/GameStateStructures.func.hpp"
#include "OpenSHC/Map/Navigation/PathFindingState.func.hpp"
#include "OpenSHC/Map/Units/TribesState.func.hpp"
#include "OpenSHC/Map/Units/UnitsState.func.hpp"
#include "OpenSHC/Random/RNG.func.hpp"
#include "OpenSHC/Game/Player/Enums/BuildingEntryInfoEnum.hpp"
#include "OpenSHC/Map/Units/UnitInstructionType.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_TribesState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"
#include "OpenSHC/Globals/SEC_RNG.hpp"

namespace OpenSHC {
namespace AI {

    using OpenSHC::Map::Units::UnitInstructionType;

    // FUNCTION: STRONGHOLDCRUSADER 0x004D1A00
    void AICState::decideOnTribeAttackLocation(uint tribeID)
    {
        if (MACRO_CALL_MEMBER(AICState_Func::checkTribeActivityPercentages, this)(tribeID, FALSE, TRUE)) {
            DAT_TribesState.tribes[tribeID].counter = 0;
            return;
        }

        int targetPlayer = DAT_TribesState.tribes[tribeID].targetPlayer_outpost;
        if (DAT_TribesState.tribes[tribeID].randomNumber == 0) {
            DAT_TribesState.tribes[tribeID].randomNumber = SEC_RNG.currentNumber2;
            MACRO_CALL_MEMBER(OpenSHC::Random::RNG_Func::nextRandomNumber2, (&SEC_RNG))();
        }

        DAT_TribesState.tribes[tribeID].counter++;
        if (DAT_TribesState.tribes[tribeID].counter
            == DAT_TribesState.tribes[tribeID].randomNumber % 6 + 7) {
            DAT_TribesState.tribes[tribeID].counter = 0;
            byte reachedWall = 0;
            int x = 0;
            int y = 0;
            int unitID = MACRO_CALL_MEMBER(
                OpenSHC::Map::Units::TribesState_Func::getUnitIDForIndexInTribe, (&DAT_TribesState))(tribeID, 0);
            if (unitID != 0
                && MACRO_CALL_MEMBER(
                    OpenSHC::Map::Navigation::PathFindingState_Func::pathFindingToAttackCastleIncludingMoat,
                    (&DAT_PathFindingState))(DAT_TribesState.tribes[tribeID].owner, targetPlayer,
                    DAT_UnitsState.units[unitID].x, DAT_UnitsState.units[unitID].y, &reachedWall,
                    &x, &y)) {
                if (reachedWall != 0) {
                    MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::relayTribeInstruction, (&DAT_UnitsState))(
                        tribeID, (UnitInstructionType)35,
                        DAT_ViewportRenderState.translationMatrix[y].addXgetTile + x, 0, 0);
                    return;
                }
                MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::relayTribeInstruction, (&DAT_UnitsState))(
                    tribeID, OpenSHC::Map::Units::UIT_FILL_MOAT, x, y, 1000);
                return;
            }
        }

        if (DAT_TribesState.tribes[tribeID].tribeSubtype1 != 182
            && DAT_TribesState.tribes[tribeID].tribeSubtype1 != 185) {
            if (MACRO_CALL_MEMBER(AICState_Func::checkTribeActivityPercentages, this)(tribeID, FALSE, FALSE))
                return;

            int targetBuildingID = DAT_TribesState.tribes[tribeID].targetBuildingID;
            if (targetBuildingID != 0
                && DAT_BuildingsState.buildings[targetBuildingID].uid
                    == DAT_TribesState.tribes[tribeID].targetBuildingUID
                && DAT_BuildingsState.buildings[targetBuildingID].fireDuration == 0
                && MACRO_CALL_MEMBER(AICState_Func::checkTribeActivityPercentages, this)(tribeID, FALSE, TRUE)) {
                if (DAT_GameState.mapAndTime.yearChanged != 0)
                    DAT_TribesState.tribes[tribeID].targetBuildingID = 0;
                return;
            }

            int buildingID
                = MACRO_CALL_MEMBER(OpenSHC::Game::GameStateStructures_Func::selectARandomBuildingOwnedByPlayer,
                    (&DAT_GameState))(targetPlayer);
            if (buildingID != 0) {
                MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::relayTribeInstruction, (&DAT_UnitsState))(
                    tribeID, OpenSHC::Map::Units::UIT_ATTACK_BUILDING, buildingID,
                    DAT_BuildingsState.buildings[buildingID].uid, 0);
                DAT_TribesState.tribes[tribeID].targetBuildingID = buildingID;
                DAT_TribesState.tribes[tribeID].targetBuildingUID
                    = DAT_BuildingsState.buildings[buildingID].uid;
                return;
            }

            DAT_TribesState.tribes[tribeID].targetBuildingID = 0;
            int destinationX = DAT_GameState.playerDataArray[targetPlayer]
                                   .buildingEntryInfos[OpenSHC::Game::Player::Enums::BEIE_CAMPGROUND]
                                   .xEntry;
            int destinationY = DAT_GameState.playerDataArray[targetPlayer]
                                   .buildingEntryInfos[OpenSHC::Game::Player::Enums::BEIE_CAMPGROUND]
                                   .yEntry;
            // in a local of its own: written inside the call, it loses the match
            int campgroundTile
                = DAT_ViewportRenderState.translationMatrix[destinationY].addXgetTile + destinationX;
            if (!MACRO_CALL_MEMBER(OpenSHC::AI::AICState_Func::canNavigateUnitsFromTileToTargetTile, this)(
                    tribeID, campgroundTile))
                return;

            MACRO_CALL_MEMBER(OpenSHC::Map::Units::TribesState_Func::commandUnitsToLocation, (&DAT_TribesState))(
                tribeID, destinationX, destinationY, 1);
            return;
        }

        int buildingID = MACRO_CALL_MEMBER(OpenSHC::Game::GameStateStructures_Func::selectARandomBuildingOwnedByPlayer,
            (&DAT_GameState))(targetPlayer);
        int destinationTile;
        if (buildingID != 0) {
            int targetUnitID = DAT_TribesState.tribes[tribeID].selectionTargetUnitID;
            if (targetUnitID != 0) {
                MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::pathfindingForAttacksUnk,
                    (&DAT_PathFindingState))(tribeID, buildingID, 1,
                    (short)DAT_TileMapState
                        .PathConnectionLayer[DAT_UnitsState.units[targetUnitID].tile],
                    targetPlayer);
                if (DAT_PathFindingState.searchQueue.destinationsArray[0].tile2OrAHelper == 0)
                    destinationTile = DAT_ViewportRenderState
                                          .translationMatrix[DAT_GameState.playerDataArray[targetPlayer]
                                                  .buildingEntryInfos[OpenSHC::Game::Player::Enums::BEIE_CAMPGROUND]
                                                  .yEntry]
                                          .addXgetTile
                        + DAT_GameState.playerDataArray[targetPlayer]
                              .buildingEntryInfos[OpenSHC::Game::Player::Enums::BEIE_CAMPGROUND]
                              .xEntry;
                else
                    destinationTile = DAT_PathFindingState.searchQueue.destinationsArray[0].tile1;
            } else {
                destinationTile = DAT_BuildingsState.buildings[buildingID].buildingEntryX
                    + DAT_ViewportRenderState
                          .translationMatrix[DAT_BuildingsState.buildings[buildingID].buildingEntryY]
                          .addXgetTile;
            }
        } else {
            destinationTile = DAT_ViewportRenderState
                                  .translationMatrix[DAT_GameState.playerDataArray[targetPlayer]
                                          .buildingEntryInfos[OpenSHC::Game::Player::Enums::BEIE_CAMPGROUND]
                                          .yEntry]
                                  .addXgetTile
                + DAT_GameState.playerDataArray[targetPlayer]
                      .buildingEntryInfos[OpenSHC::Game::Player::Enums::BEIE_CAMPGROUND]
                      .xEntry;
        }

        if (destinationTile == 0)
            return;

        int destinationY = DAT_ViewportRenderState.tileTranslationMatrix_YComponent[destinationTile];
        int destinationX
            = destinationTile - DAT_ViewportRenderState.translationMatrix[destinationY].addXgetTile;
        // tested this way round, so that sendUnitsToCampfire is the last statement: the other way loses the match
        if (MACRO_CALL_MEMBER(OpenSHC::AI::AICState_Func::canNavigateUnitsFromTileToTargetTile, this)(
                tribeID, destinationTile)) {
            MACRO_CALL_MEMBER(OpenSHC::Map::Units::TribesState_Func::commandUnitsToLocation, (&DAT_TribesState))(
                tribeID, destinationX, destinationY, 1);
            return;
        }
        MACRO_CALL_MEMBER(OpenSHC::AI::AICState_Func::sendUnitsToCampfire, this)(tribeID, targetPlayer);
    }
}
}
