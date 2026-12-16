#include "../Entities.func.hpp"

#include "OpenSHC/IO/LowLevelMemory.func.hpp"
#include "OpenSHC/Map/Entities/EntityState.func.hpp"
#include "OpenSHC/Map/Entities/Entity.hpp"
#include "OpenSHC/Map/Entities/EntityType.hpp"

#include "OpenSHC/Globals/DAT_CurrentEntityID.hpp"
#include "OpenSHC/Globals/DAT_EntityState.hpp"
#include "OpenSHC/Globals/DAT_LowLevelMemory.hpp"

namespace OpenSHC {
namespace Map {

    // FUNCTION: STRONGHOLDCRUSADER 0x00404A70
    void Entities::VersionUpgradeDeleteSeagull()
    {
        for (DAT_CurrentEntityID = 1; (int)DAT_CurrentEntityID < 3000;
            ++DAT_CurrentEntityID) {
            if (DAT_EntityState.entityArray[DAT_CurrentEntityID].logicalState == 2
                && DAT_EntityState.entityArray[DAT_CurrentEntityID].entityType
                    == Entities::ET_SEAGULLUnk) {
                MACRO_CALL_MEMBER(Entities::EntityState_Func::deleteEntity, (&DAT_EntityState))(
                    DAT_CurrentEntityID);
            }
        }
        for (int i = 0; i < 100; ++i) {
            MACRO_CALL_MEMBER(OpenSHC::IO::LowLevelMemory_Func::fillMemory_ByteValue, (&DAT_LowLevelMemory))(
                sizeof(DAT_EntityState.seagullArray[i]), 0, &DAT_EntityState.seagullArray[i]);
        }
    }

}
}
