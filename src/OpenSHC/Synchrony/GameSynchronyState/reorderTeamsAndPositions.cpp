#include "../../Synchrony.func.hpp"

#include "OpenSHC/Synchrony/GameSynchronyState.func.hpp"
#include "OpenSHC/Commands/GameCommandType.hpp"
#include "OpenSHC/Game/GameMode.hpp"
#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"

#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"

namespace OpenSHC {
namespace Synchrony {

    using Commands::GameCommandType;
    using Game::GameMode;
    using WindowsHelper::Enums::BOOLEnum;

    // FUNCTION: STRONGHOLDCRUSADER 0x0048C7B0
    BOOLEnum GameSynchronyState::reorderTeamsAndPositions()
    {
        int activeCount = 0;
        memset(&this->DAT_RoundTableOrderArray[1], 0, 8);
        // teamCounts[0] counts the players in any team, teamCounts[1..4] the players of each team
        int teamCounts[5];
        int placed[9];
        memset(&placed[1], 0, sizeof(placed) - sizeof(placed[0]));
        for (int team = 0; team < 5; team++) {
            teamCounts[team] = 0;
        }
        for (int slot = 1; slot < 9; slot++) {
            if (DAT_GameSynchronyState::instance.currentPlayerFullIDArray[slot] == -1
                && DAT_GameSynchronyState::instance.currentAIArray[slot] == 0) {
                this->DAT_PlayerGroupArray[slot] = -1;
                continue;
            }
            if (this->DAT_PlayerGroupArray[slot] < 0) {
                this->DAT_PlayerGroupArray[slot] = 0;
            }
            int const team = this->DAT_PlayerGroupArray[slot];
            teamCounts[team]++;
            if (team != 0) {
                teamCounts[0]++;
            }
            activeCount++;
        }
        // a team holding every teamed player, or a single one, is no team
        for (int team = 1; team <= 4; team++) {
            int const count = teamCounts[team];
            if (count < 1) {
                continue;
            }
            if (count == teamCounts[0]) {
                for (int slot = 1; slot < 9; slot++) {
                    if (this->DAT_PlayerGroupArray[slot] >= 0) {
                        this->DAT_PlayerGroupArray[slot] = 0;
                    }
                }
                teamCounts[team] = 0;
                break;
            }
            if (count == 1) {
                for (int slot = 1; slot < 9; slot++) {
                    if (this->DAT_PlayerGroupArray[slot] == team) {
                        this->DAT_PlayerGroupArray[slot] = 0;
                    }
                }
                teamCounts[team] = 0;
            }
        }
        // close the gaps between the team numbers
        for (int team = 1; team <= 3; team++) {
            if (teamCounts[team] != 0 || teamCounts[team + 1] == 0) {
                continue;
            }
            for (int slot = 1; slot < 9; slot++) {
                if (this->DAT_PlayerGroupArray[slot] > team) {
                    this->DAT_PlayerGroupArray[slot]--;
                }
            }
            for (int next = team + 1; next <= 4; next++) {
                teamCounts[next - 1] = teamCounts[next];
            }
        }
        // seat the players team by team, the teamless (0) last
        for (int seat = 1; seat <= activeCount; seat++) {
            int bestSlot = -1;
            int bestTeam = -1;
            for (int slot = 1; slot < 9; slot++) {
                if (this->DAT_PlayerGroupArray[slot] < 0 || placed[slot] != 0) {
                    continue;
                }
                int team = this->DAT_PlayerGroupArray[slot];
                if (team == 0) {
                    team = 10;
                }
                if (team < bestTeam || bestSlot == -1) {
                    bestSlot = slot;
                    bestTeam = team;
                }
            }
            if (bestSlot < 0) {
                break;
            }
            DAT_GameSynchronyState::instance.DAT_RoundTableOrderArray[seat] = bestSlot;
            placed[bestSlot] = 1;
        }
        if (DAT_GameSynchronyState::instance.currentGameMode != Game::GM_SKIRMISH_SINGLE_PLAYER
            && DAT_GameSynchronyState::instance.isHost) {
            // command 110 has no name in GameCommandType yet
            MACRO_CALL_MEMBER(Synchrony::GameSynchronyState_Func::queueCommand, DAT_GameSynchronyState::ptr)(
                (GameCommandType)110);
            MACRO_CALL_MEMBER(Synchrony::GameSynchronyState_Func::queueCommand, DAT_GameSynchronyState::ptr)(
                Commands::GCT_HOST_ANNOUNCE_TEAMS_AND_POSITIONS);
        }
        return TRUE;
    }

}
}
