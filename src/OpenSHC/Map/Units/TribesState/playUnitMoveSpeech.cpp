#include "../TribesState.func.hpp"

#include "OpenSHC/Audio/SFX/SFXState.func.hpp"
#include "OpenSHC/Map/Units/UnitsState.func.hpp"
#include "OpenSHC/Audio/SFX/SpeechEffectID.hpp"

#include "OpenSHC/Globals/DAT_SFXState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"

namespace OpenSHC {
namespace Map {
    namespace Units {

        // FUNCTION: STRONGHOLDCRUSADER 0x00521EF0
        void TribesState::playUnitMoveSpeech(int tribeID)
        {
            int const unitID
                = MACRO_CALL_MEMBER(Map::Units::UnitsState_Func::selectionContainsCombatUnit, (&DAT_UnitsState))(1);
            UnitType unitType;
            {
                int selectedCount;
                unitType = MACRO_CALL_MEMBER(Map::Units::TribesState_Func::getMajoritySelectedUnitType, this)(
                    tribeID, &selectedCount);
            }
            switch (unitType) {
            case Map::Units::UT_E_ARCHER:
            case Map::Units::UT_E_XBOW:
            case Map::Units::UT_A_ARCHER:
            case Map::Units::UT_A_SLINGER:
            case Map::Units::UT_A_HARCHER:
            case Map::Units::UT_A_FIRETHROWER:
                MACRO_CALL_MEMBER(Audio::SFX::SFXState_Func::playUnitSpeech, (&DAT_SFXState))(unitType, 29);
                return;
            case Map::Units::UT_S_CATAPULT:
                if (DAT_UnitsState.units[unitID]
                        .digTileX__OR__countCurrentlyManningEnginers__OR__forCowsRandomBelow300
                    != 0) {
                    if (DAT_UnitsState.units[unitID].stoneAmmunition < 1) {
                        MACRO_CALL_MEMBER(Audio::SFX::SFXState_Func::playSpeechSFX, (&DAT_SFXState))(
                            Audio::SFX::SEID_RESOURCE_NEED25);
                        return;
                    }
                    MACRO_CALL_MEMBER(Audio::SFX::SFXState_Func::playUnitSpeech, (&DAT_SFXState))(unitType, 16);
                }
                break;
            case Map::Units::UT_S_TREBUCHET:
                if (DAT_UnitsState.units[unitID]
                        .digTileX__OR__countCurrentlyManningEnginers__OR__forCowsRandomBelow300
                    != 0) {
                    if (DAT_UnitsState.units[unitID].stoneAmmunition < 1) {
                        MACRO_CALL_MEMBER(Audio::SFX::SFXState_Func::playSpeechSFX, (&DAT_SFXState))(
                            Audio::SFX::SEID_RESOURCE_NEED25);
                        return;
                    }
                    MACRO_CALL_MEMBER(Audio::SFX::SFXState_Func::playUnitSpeech, (&DAT_SFXState))(unitType, 17);
                }
                break;
            case Map::Units::UT_S_MANGONEL:
                if (DAT_UnitsState.units[unitID]
                        .digTileX__OR__countCurrentlyManningEnginers__OR__forCowsRandomBelow300
                    != 0) {
                    MACRO_CALL_MEMBER(Audio::SFX::SFXState_Func::playUnitSpeech, (&DAT_SFXState))(unitType, 15);
                }
                break;
            case Map::Units::UT_S_BALLISTA:
            case Map::Units::UT_S_FBALLISTA:
                if (DAT_UnitsState.units[unitID]
                        .digTileX__OR__countCurrentlyManningEnginers__OR__forCowsRandomBelow300
                    != 0) {
                    MACRO_CALL_MEMBER(Audio::SFX::SFXState_Func::playUnitSpeech, (&DAT_SFXState))(unitType, 18);
                }
                break;
            case Map::Units::UT_S_BATTERINGRAM:
                if (DAT_UnitsState.units[unitID]
                        .digTileX__OR__countCurrentlyManningEnginers__OR__forCowsRandomBelow300
                    != 0) {
                    MACRO_CALL_MEMBER(Audio::SFX::SFXState_Func::playUnitSpeech, (&DAT_SFXState))(unitType, 19);
                }
            }
        }

    }
}
}
