#include "../TribesState.func.hpp"

#include "OpenSHC/Map/Units/TroopValueState.func.hpp"
#include "OpenSHC/AI/Tribes/AITribeType.hpp"
#include "OpenSHC/Game/GameMode.hpp"

#include "OpenSHC/Globals/DAT_CurrentTribeID.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_TroopValueState.hpp"

namespace OpenSHC {
namespace Map {
    namespace Units {

        // FUNCTION: STRONGHOLDCRUSADER 0x0052B860
        void TribesState::updateTribes()
        {
            uint const tickSlot = DAT_GameCore.mapTimeInTicks & 0x1f;
            DAT_GameState.mapAndTime.eventCountdownRabbitInfestation--;
            DAT_CurrentTribeID = 1;
            do {
                if (this->tribes[DAT_CurrentTribeID].tribeState == 2) {
                    if (this->tribes[DAT_CurrentTribeID].countdown2 > 0) {
                        this->tribes[DAT_CurrentTribeID].countdown2--;
                    }
                    if ((DAT_CurrentTribeID & 0x1f) == tickSlot) {
                        MACRO_CALL_MEMBER(TribesState_Func::computeTribePercentages, this)(
                            DAT_CurrentTribeID);
                    }
                    if (DAT_GameSynchronyState
                                .currentPlayerFullIDArray[this->tribes[DAT_CurrentTribeID].owner]
                            != -1
                        || DAT_GameSynchronyState.currentGameMode != Game::GM_SOLITARY) {
                        // human players: only the animal tribes keep their own behaviour
                        switch (this->tribes[DAT_CurrentTribeID].tribeType) {
                        case 13:
                            MACRO_CALL_MEMBER(TribesState_Func::processDeerMoving, this)(DAT_CurrentTribeID);
                            break;
                        case 14:
                            MACRO_CALL_MEMBER(TribesState_Func::updateLionWolfTribeBehavior, this)(
                                DAT_CurrentTribeID);
                            break;
                        case 15:
                            MACRO_CALL_MEMBER(TribesState_Func::updateRabbitTribeBehavior, this)(
                                DAT_CurrentTribeID);
                            break;
                        case 16:
                            MACRO_CALL_MEMBER(TribesState_Func::updateCamelTribeBehavior, this)(
                                DAT_CurrentTribeID);
                            break;
                        default:
                            MACRO_CALL_MEMBER(TribesState_Func::updateTribeCombatStanceBehavior, this)(
                                DAT_CurrentTribeID);
                            break;
                        }
                    } else {
                        switch (this->tribes[DAT_CurrentTribeID].tribeType) {
                        case AI::Tribes::AITT_TUNNELERS:
                        case AI::Tribes::AITT_ARCHERS:
                        case AI::Tribes::AITT_LADDERMEN:
                        case AI::Tribes::AITT_SPEARMEN:
                        case AI::Tribes::AITT_PIKEMEN:
                        case AI::Tribes::AITT_CROSSBOWMEN:
                        case AI::Tribes::AITT_SWORDSMEN:
                        case AI::Tribes::AITT_MACEMEN:
                        case AI::Tribes::AITT_KNIGHTS:
                        case AI::Tribes::AITT_ENGINEERS:
                        case AI::Tribes::AITT_HOPS_FARMER_UNK:
                        case 19:
                        case 20:
                        case 21:
                        case AI::Tribes::AITT_CATAPULT:
                        case AI::Tribes::AITT_TREBUCHET:
                        case AI::Tribes::AITT_FIRE_BALLISTA:
                        case AI::Tribes::AITT_ARAB_ARCHER:
                        case AI::Tribes::AITT_ARAB_SLAVE:
                        case AI::Tribes::AITT_ARAB_SLINGER:
                        case AI::Tribes::AITT_ARAB_ASSASSIN:
                        case AI::Tribes::AITT_ARAB_HORSE_ARCHER:
                        case AI::Tribes::AITT_ARAB_SWORDSMAN:
                        case AI::Tribes::AITT_ARAB_FIRETHROWER:
                            MACRO_CALL_MEMBER(TroopValueState_Func::updateTribeBehaviorBasedOnBehaviorType,
                                (&DAT_TroopValueState))(DAT_CurrentTribeID);
                            break;
                        case 13:
                            MACRO_CALL_MEMBER(TribesState_Func::processDeerMoving, this)(DAT_CurrentTribeID);
                            break;
                        case 14:
                            MACRO_CALL_MEMBER(TribesState_Func::updateLionWolfTribeBehavior, this)(
                                DAT_CurrentTribeID);
                            break;
                        case 15:
                            MACRO_CALL_MEMBER(TribesState_Func::updateRabbitTribeBehavior, this)(
                                DAT_CurrentTribeID);
                            break;
                        case 16:
                            MACRO_CALL_MEMBER(TribesState_Func::updateCamelTribeBehavior, this)(
                                DAT_CurrentTribeID);
                            break;
                        case 17:
                        case 18:
                            MACRO_CALL_MEMBER(TribesState_Func::markTribeAsAnimalTribe, this)(
                                DAT_CurrentTribeID);
                            break;
                        default:
                            MACRO_CALL_MEMBER(TribesState_Func::updateTribeCombatStanceBehavior, this)(
                                DAT_CurrentTribeID);
                            break;
                        }
                    }
                    if (this->tribes[DAT_CurrentTribeID].countdown != 0) {
                        this->tribes[DAT_CurrentTribeID].countdown--;
                    }
                }
                DAT_CurrentTribeID++;
            } while ((int)DAT_CurrentTribeID < countof(this->tribes));
        }

    } // namespace Units
} // namespace Map
} // namespace OpenSHC
