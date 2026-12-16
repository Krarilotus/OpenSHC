#include "../Entities.func.hpp"

#include "OpenSHC/Map/Entities/EntityState.func.hpp"
#include "OpenSHC/Map/Entities/Entity.hpp"

#include "OpenSHC/Globals/DAT_CurrentEntityID.hpp"
#include "OpenSHC/Globals/DAT_EntityState.hpp"

namespace OpenSHC {
namespace Map {

    // FUNCTION: STRONGHOLDCRUSADER 0x00408250
    void Entities::VersionUpgradeFirst25Entities()
    {
        for (DAT_CurrentEntityID = 1; (int)DAT_CurrentEntityID < 25;
            ++DAT_CurrentEntityID) {
            int entityID = DAT_CurrentEntityID;
            if (DAT_EntityState.entityArray[entityID].logicalState == 2) {
                MACRO_CALL_MEMBER(Entities::EntityState_Func::removeEntityFromTileLinkedList, (&DAT_EntityState))(
                    entityID);
                MACRO_CALL_MEMBER(Entities::EntityState_Func::processEntityHitBuildingOrUnit, (&DAT_EntityState))(
                    entityID);
            }
        }
    }

}
}
