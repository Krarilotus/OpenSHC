#include "../SoundSystem.func.hpp"

#include "OpenSHC/Random/RNG.func.hpp"

#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_SoundEffectsHelperData1.hpp"
#include "OpenSHC/Globals/DAT_TroopValueState.hpp"
#include "OpenSHC/Globals/SEC_RNG.hpp"

namespace OpenSHC {
namespace Audio {
    namespace MSS {

        // FUNCTION: STRONGHOLDCRUSADER 0x0047A130
        void SoundSystem::mapLoadingAndLaunchGameRelated1()
        {
            DAT_SoundEffectsHelperData1_ptr->SEC_Section1079.musicState = 1;
            DAT_SoundEffectsHelperData1_ptr->SEC_Section1079.field_0x4 = SEC_RNG_ptr->currentNumber1 % 4;
            MACRO_CALL_MEMBER(Random::RNG_Func::nextRandomNumber1, (&SEC_RNG))();
            DAT_SoundEffectsHelperData1_ptr->SEC_Section1079.incrementorUpTo4 = SEC_RNG_ptr->currentNumber1 % 4 + 1;
            DAT_GameCore_ptr->cowPoisonTrackerUnk = 0;
            DAT_GameCore_ptr->someSoundMatchTime_1 = DAT_GameCore_ptr->mapTimeInTicks;
            DAT_GameCore_ptr->battleLevel = 0;
            DAT_GameCore_ptr->battleLevel2 = 0;
            DAT_GameCore_ptr->field_0x90 = 0;
            DAT_TroopValueState_ptr->attackInfo.delayedWaveAssignmentCount = 0;
            DAT_TroopValueState_ptr->attackInfo.buildingDamageEventCount = 0;
            DAT_TroopValueState_ptr->attackInfo.enemyUnitsInsideCastleCount = 0;
            DAT_SoundEffectsHelperData1_ptr->field_0x3c = 0;
        }

    }
}
}
