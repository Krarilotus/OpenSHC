#include "../Commands.func.hpp"

#include "OpenSHC/Map/Buildings/BuildingsState.func.hpp"
#include "OpenSHC/Map/TileMapState.func.hpp"
#include "OpenSHC/Synchrony/GameSynchronyState.func.hpp"
#include "OpenSHC/Synchrony/GameCommandParameterLocation.hpp"
#include "OpenSHC/Synchrony/GameCommandParameterReadWrite.hpp"
#include "OpenSHC/Synchrony/GameCommandScheduling.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"

namespace OpenSHC {
namespace Synchrony {

    // FUNCTION: STRONGHOLDCRUSADER 0x004826C0
    void Commands::ClickDestroy()
    {
        DAT_GameSynchronyState.DAT_CommandSize = 5;
        if (DAT_GameSynchronyState.DAT_CommandActionPlan == OpenSHC::Synchrony::GCS_SCHEDULE_AND_SEND) {
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
                (&DAT_GameSynchronyState))(&DAT_GameSynchronyState.DAT_GameCommandParam0, 4,
                OpenSHC::Synchrony::GCPL_DYNAMIC_COMMAND_DATA_ADDRESS,
                OpenSHC::Synchrony::GCPRW_SERIALIZE_INTO_PARAM_1);
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
                (&DAT_GameSynchronyState))(&DAT_GameSynchronyState.DAT_GameCommandParam1, 1,
                OpenSHC::Synchrony::GCPL_DYNAMIC_COMMAND_DATA_ADDRESS,
                OpenSHC::Synchrony::GCPRW_SERIALIZE_INTO_PARAM_1);
            return;
        }
        if (DAT_GameSynchronyState.DAT_CommandActionPlan != OpenSHC::Synchrony::GCS_EXECUTE) {
            return;
        }
        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
            (&DAT_GameSynchronyState))(&DAT_GameSynchronyState.DAT_GameCommandParam0, 4,
            OpenSHC::Synchrony::GCPL_DYNAMIC_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_DESERIALIZE_FROM_PARAM1);
        char readBuffer;
        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
            (&DAT_GameSynchronyState))(&readBuffer, 1, OpenSHC::Synchrony::GCPL_DYNAMIC_COMMAND_DATA_ADDRESS,
            OpenSHC::Synchrony::GCPRW_DESERIALIZE_FROM_PARAM1);
        DAT_GameSynchronyState.DAT_GameCommandParam1 = readBuffer;
        if (DAT_GameSynchronyState.DAT_GameCommandParam1 == -1) {
            uint const moatID = MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::returnOwnedMoatAtTile,
                (&DAT_TileMapState))(DAT_GameSynchronyState.DAT_GameCommandParam0);
            int const tile = DAT_GameSynchronyState.DAT_GameCommandParam0;
            if (moatID != 0) {
                DAT_TileMapState.moats[moatID].fillProgress = 0;
                MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::removeMoat, (&DAT_TileMapState))(moatID, tile);
            }
            DAT_TileMapState.MiscDisplayLayer[DAT_GameSynchronyState.DAT_GameCommandParam0]
                &= ~1024;
            return;
        }
        if (DAT_TileMapState.HeightLayer[DAT_GameSynchronyState.DAT_GameCommandParam0]
                - DAT_TileMapState.DefaultHeightLayer[DAT_GameSynchronyState.DAT_GameCommandParam0]
            <= 60) {
            DAT_GameSynchronyState.DAT_GameCommandParam1
                = (int)DAT_GameSynchronyState.DAT_GameCommandParam1 / 2;
        }
        MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::giveBackResourceForDestroyedBuilding,
            (&DAT_BuildingsState))(-1, DAT_GameSynchronyState.protocolInvokerPlayerID,
            DAT_GameSynchronyState.DAT_GameCommandParam1);
        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::spawnEraserTileEffect, (&DAT_TileMapState))(
            DAT_GameSynchronyState.protocolInvokerPlayerID,
            DAT_GameSynchronyState.DAT_GameCommandParam0);
    }

}
}
