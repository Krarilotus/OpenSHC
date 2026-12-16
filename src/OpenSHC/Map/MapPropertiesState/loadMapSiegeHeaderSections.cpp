#include "../MapPropertiesState.func.hpp"

#include "OpenSHC/IO/FilePackager.func.hpp"
#include "OpenSHC/IO/ResourceManager.func.hpp"

#include "OpenSHC/Globals/DAT_MapDefinedData.hpp"
#include "OpenSHC/Globals/DAT_MapPropertiesState.hpp"
#include "OpenSHC/Globals/DAT_ResourceManager.hpp"
#include "OpenSHC/Globals/FilePackagerObj.hpp"

namespace OpenSHC {
namespace Map {

    // FUNCTION: STRONGHOLDCRUSADER 0x004C3110
    void MapPropertiesState::loadMapSiegeHeaderSections(char* mapName)
    {
        MACRO_CALL_MEMBER(IO::ResourceManager_Func::resolveResourceFileName, (&DAT_ResourceManager))(
            IO::FRT_MAPS, mapName);
        MACRO_CALL_MEMBER(IO::FilePackager_Func::readMapHeaderSectionByID, (&FilePackagerObj))(
            DAT_MapDefinedData.MapSectionAddressArray, 1063);
        MACRO_CALL_MEMBER(IO::FilePackager_Func::readMapHeaderSectionByID, (&FilePackagerObj))(
            DAT_MapDefinedData.MapSectionAddressArray, 1062);
        MACRO_CALL_MEMBER(IO::FilePackager_Func::readMapHeaderSectionByID, (&FilePackagerObj))(
            DAT_MapDefinedData.MapSectionAddressArray, 1064);
        MACRO_CALL_MEMBER(IO::FilePackager_Func::readMapHeaderSectionByID, (&FilePackagerObj))(
            DAT_MapDefinedData.MapSectionAddressArray, 1056);
        MACRO_CALL_MEMBER(IO::FilePackager_Func::readMapHeaderSectionByID, (&FilePackagerObj))(
            DAT_MapDefinedData.MapSectionAddressArray, 1057);
        if (FilePackagerObj.versionNumOfCurrentFileTypeUnk < 154) {
            MACRO_CALL_MEMBER(MapPropertiesState_Func::removeProcessedInvasionEvents, (&DAT_MapPropertiesState))();
        }
    }

}
}
