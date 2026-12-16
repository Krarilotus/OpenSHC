#include "../UnitsState.func.hpp"

#include "OpenSHC/Audio/SFX/SFXState.func.hpp"
#include "OpenSHC/Map/Units/TribesState.func.hpp"
#include "OpenSHC/Audio/SFX/SpeechEffectID.hpp"
#include "OpenSHC/Map/Units/UnitLogicState.hpp"
#include "OpenSHC/Map/Units/UnitType.hpp"
#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"

#include "OpenSHC/Globals/DAT_CurrentUnitSlotID.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_SFXState.hpp"
#include "OpenSHC/Globals/DAT_TribesState.hpp"
#include "OpenSHC/Globals/DAT_UIDragDropDefinedData.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"

namespace OpenSHC {
namespace Map {
    namespace Units {

        using OpenSHC::Map::Units::UnitType;

        // FUNCTION: STRONGHOLDCRUSADER 0x00535BC0
        void UnitsState::playerMakeUnitSelection(int playerID, int tribeID)
        {
            this->unitCountOfSelection[playerID] = 0;
            for (DAT_CurrentUnitSlotID = 1; DAT_CurrentUnitSlotID < this->maxUnitCount;
                ++DAT_CurrentUnitSlotID) {
                if (this->units[DAT_CurrentUnitSlotID].logicalState == OpenSHC::Map::Units::ULS_NORMAL
                    && !this->units[DAT_CurrentUnitSlotID].dying
                    && this->units[DAT_CurrentUnitSlotID].owner == playerID
                    && MACRO_CALL_MEMBER(OpenSHC::Map::Units::TribesState_Func::unitIsSelectedByPlayer,
                        (&DAT_TribesState))(DAT_CurrentUnitSlotID)) {
                    this->units[DAT_CurrentUnitSlotID].ifSelectedThenPlayerID = playerID;
                    this->units[DAT_CurrentUnitSlotID].selectionRelatedFlag = 1;
                    ++this->unitCountOfSelection[playerID];
                }
            }
            MACRO_CALL_MEMBER(OpenSHC::Map::Units::TribesState_Func::snapshotSelectionTribeAndComputeStance,
                (&DAT_TribesState))(playerID);
            MACRO_CALL_MEMBER(OpenSHC::Map::Units::TribesState_Func::removeSelectedUnitsFromTheirCurrentTribes,
                (&DAT_TribesState))(playerID);
            int _newTribeID = MACRO_CALL_MEMBER(
                OpenSHC::Map::Units::TribesState_Func::createPlayerTribe, (&DAT_TribesState))(playerID, 1, tribeID);
            MACRO_CALL_MEMBER(OpenSHC::Map::Units::TribesState_Func::addUnitsToTribeAndComputeMovementSpeed,
                (&DAT_TribesState))(playerID, _newTribeID);
            MACRO_CALL_MEMBER(OpenSHC::Map::Units::TribesState_Func::importStoredInfoFromSlot0, (&DAT_TribesState))(
                playerID, _newTribeID);
            if (DAT_TribesState.tribes[_newTribeID].owner
                != DAT_GameSynchronyState.currentPlayerSlotID) {
                DAT_UIDragDropDefinedData.MenuView_TriggerInitial = TRUE;
                return;
            }
            UnitType _unitType = MACRO_CALL_MEMBER(OpenSHC::Map::Units::TribesState_Func::getMajoritySelectedUnitType,
                (&DAT_TribesState))(_newTribeID, NULL);
            if (_unitType == OpenSHC::Map::Units::UT_S_CATAPULT || _unitType == OpenSHC::Map::Units::UT_S_TOWER
                || _unitType == OpenSHC::Map::Units::UT_S_BATTERINGRAM || _unitType == OpenSHC::Map::Units::UT_S_SHIELD
                || _unitType == OpenSHC::Map::Units::UT_S_BALLISTA || _unitType == OpenSHC::Map::Units::UT_S_FBALLISTA
                || _unitType == OpenSHC::Map::Units::UT_S_TREBUCHET
                || _unitType == OpenSHC::Map::Units::UT_S_MANGONEL) {
                int _siegeEngineUnitID = DAT_TribesState.tribes[_newTribeID].selectionTargetUnitID;
                int _remainingEngineers
                    = MACRO_CALL_MEMBER(OpenSHC::Map::Units::UnitsState_Func::getRemainingRequiredEngineers,
                        (&DAT_UnitsState))(_siegeEngineUnitID);
                if (_remainingEngineers > 0) {
                    if (DAT_UnitsState.units[_siegeEngineUnitID]
                                .digTileX__OR__countCurrentlyManningEnginers__OR__forCowsRandomBelow300
                            == 0
                        || _remainingEngineers > 3) {
                        MACRO_CALL_MEMBER(OpenSHC::Audio::SFX::SFXState_Func::playUnitSpeechEffect, (&DAT_SFXState))(
                            14);
                    } else if (_remainingEngineers == 1) {
                        MACRO_CALL_MEMBER(OpenSHC::Audio::SFX::SFXState_Func::playUnitSpeechEffect, (&DAT_SFXState))(
                            11);
                    } else if (_remainingEngineers == 2) {
                        MACRO_CALL_MEMBER(OpenSHC::Audio::SFX::SFXState_Func::playUnitSpeechEffect, (&DAT_SFXState))(
                            12);
                    } else if (_remainingEngineers == 3) {
                        MACRO_CALL_MEMBER(OpenSHC::Audio::SFX::SFXState_Func::playUnitSpeechEffect, (&DAT_SFXState))(
                            13);
                    }
                    DAT_UIDragDropDefinedData.MenuView_TriggerInitial = TRUE;
                    return;
                }
                if (_unitType == OpenSHC::Map::Units::UT_S_CATAPULT
                    || _unitType == OpenSHC::Map::Units::UT_S_TREBUCHET) {
                    if ((DAT_UnitsState.units[_siegeEngineUnitID].unitType
                                == OpenSHC::Map::Units::UT_S_CATAPULT
                            || DAT_UnitsState.units[_siegeEngineUnitID].unitType
                                == OpenSHC::Map::Units::UT_S_TREBUCHET)
                        && DAT_UnitsState.units[_siegeEngineUnitID].stoneAmmunition < 1) {
                        MACRO_CALL_MEMBER(OpenSHC::Audio::SFX::SFXState_Func::playSpeechSFX, (&DAT_SFXState))(
                            OpenSHC::Audio::SFX::SEID_RESOURCE_NEED25);
                        DAT_UIDragDropDefinedData.MenuView_TriggerInitial = TRUE;
                        return;
                    }
                }
            }
            MACRO_CALL_MEMBER(OpenSHC::Audio::SFX::SFXState_Func::playUnitSpeech, (&DAT_SFXState))(_unitType, 0);
            DAT_UIDragDropDefinedData.MenuView_TriggerInitial = TRUE;
        }

    }
}
}
