#include "../Commands.func.hpp"

#include "OpenSHC/Game/GameStateStructures.func.hpp"
#include "OpenSHC/IO/LowLevelMemory.func.hpp"
#include "OpenSHC/Map/TileMapState.func.hpp"
#include "OpenSHC/Map/WildlifeState.func.hpp"
#include "OpenSHC/Synchrony/GameSynchronyState.func.hpp"
#include "OpenSHC/UI/MinimapViewState.func.hpp"
#include "OpenSHC/Synchrony/GameCommandParameterLocation.hpp"
#include "OpenSHC/Synchrony/GameCommandParameterReadWrite.hpp"
#include "OpenSHC/Synchrony/GameCommandScheduling.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_EntityState.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_LandscapeState.hpp"
#include "OpenSHC/Globals/DAT_LowLevelMemory.hpp"
#include "OpenSHC/Globals/DAT_MinimapViewState.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/DAT_WildlifeState.hpp"
#include "OpenSHC/Globals/SEC_RNG.hpp"

namespace OpenSHC {
namespace Synchrony {

    // FUNCTION: STRONGHOLDCRUSADER 0x0048FCB0
    void Commands::ResyncResumeCS()
    {
        DAT_GameSynchronyState.DAT_GameCommandArray[DAT_GameSynchronyState.DAT_CurrentGameCommandID]
            .time = 0;
        DAT_GameSynchronyState.DAT_CommandSize = 64;
        if (DAT_GameSynchronyState.DAT_CommandActionPlan == OpenSHC::Synchrony::GCS_SCHEDULE_AND_SEND) {
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
                (&DAT_GameSynchronyState))(&DAT_GameCore.uniqueGameObjectTracker, 4,
                OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_SERIALIZE_INTO_PARAM_1);
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
                (&DAT_GameSynchronyState))(&SEC_RNG.currentNumber2, 4,
                OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_SERIALIZE_INTO_PARAM_1);
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
                (&DAT_GameSynchronyState))(&SEC_RNG.index2, 4,
                OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_SERIALIZE_INTO_PARAM_1);
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
                (&DAT_GameSynchronyState))(&DAT_TileMapState.SEC_Section1052, 4,
                OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_SERIALIZE_INTO_PARAM_1);
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
                (&DAT_GameSynchronyState))(&DAT_TileMapState.SEC_Section1053, 4,
                OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_SERIALIZE_INTO_PARAM_1);
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
                (&DAT_GameSynchronyState))(&DAT_TileMapState.SEC_Section1054, 4,
                OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_SERIALIZE_INTO_PARAM_1);
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
                (&DAT_GameSynchronyState))(&DAT_TileMapState.moatTileCount, 4,
                OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_SERIALIZE_INTO_PARAM_1);
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
                (&DAT_GameSynchronyState))(&DAT_LandscapeState.wind,
                sizeof(DAT_LandscapeState.wind), OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS,
                OpenSHC::Synchrony::GCPRW_SERIALIZE_INTO_PARAM_1);
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
                (&DAT_GameSynchronyState))(&DAT_GameCore.mapTimeInTicks, 4,
                OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_SERIALIZE_INTO_PARAM_1);
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
                (&DAT_GameSynchronyState))(&DAT_GameState.gameTicksLoadBalancer, 4,
                OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_SERIALIZE_INTO_PARAM_1);
            DAT_GameSynchronyState.DAT_CommandActionPlan = OpenSHC::Synchrony::GCS_EXECUTE;
            return;
        }
        if (DAT_GameSynchronyState.DAT_CommandActionPlan != OpenSHC::Synchrony::GCS_EXECUTE) {
            return;
        }
        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
            (&DAT_GameSynchronyState))(&DAT_GameCore.uniqueGameObjectTracker, 4,
            OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_DESERIALIZE_FROM_PARAM1);
        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
            (&DAT_GameSynchronyState))(&SEC_RNG.currentNumber2, 4,
            OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_DESERIALIZE_FROM_PARAM1);
        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
            (&DAT_GameSynchronyState))(&SEC_RNG.index2, 4,
            OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_DESERIALIZE_FROM_PARAM1);
        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
            (&DAT_GameSynchronyState))(&DAT_TileMapState.SEC_Section1052, 4,
            OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_DESERIALIZE_FROM_PARAM1);
        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
            (&DAT_GameSynchronyState))(&DAT_TileMapState.SEC_Section1053, 4,
            OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_DESERIALIZE_FROM_PARAM1);
        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
            (&DAT_GameSynchronyState))(&DAT_TileMapState.SEC_Section1054, 4,
            OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_DESERIALIZE_FROM_PARAM1);
        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
            (&DAT_GameSynchronyState))(&DAT_TileMapState.moatTileCount, 4,
            OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_DESERIALIZE_FROM_PARAM1);
        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
            (&DAT_GameSynchronyState))(&DAT_LandscapeState.wind, sizeof(DAT_LandscapeState.wind),
            OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_DESERIALIZE_FROM_PARAM1);
        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
            (&DAT_GameSynchronyState))(&DAT_GameCore.mapTimeInTicks, 4,
            OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_DESERIALIZE_FROM_PARAM1);
        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::serializeOrDeserializeCommandParameter,
            (&DAT_GameSynchronyState))(&DAT_GameState.gameTicksLoadBalancer, 4,
            OpenSHC::Synchrony::GCPL_FIXED_COMMAND_DATA_ADDRESS, OpenSHC::Synchrony::GCPRW_DESERIALIZE_FROM_PARAM1);
        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::collectCliffEdgeTilesForClimbData, (&DAT_TileMapState))();
        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::generateDustClouds, (&DAT_TileMapState))();
        DAT_GameSynchronyState.syncStatus = 3;
        DAT_PathFindingState.searchGeneration = 1;
        MACRO_CALL_MEMBER(OpenSHC::IO::LowLevelMemory_Func::fillMemory_ByteValue, (&DAT_LowLevelMemory))(
            sizeof(DAT_TileMapState.WalkLayer), 0, DAT_TileMapState.WalkLayer);
        for (int row = 0; row < 40; ++row) {
            MACRO_CALL_MEMBER(OpenSHC::Map::WildlifeState_Func::updateWildlifeGrid, (&DAT_WildlifeState))(row);
        }
        MACRO_CALL_MEMBER(OpenSHC::UI::MinimapViewState_Func::triggerMinimapRedraw, (&DAT_MinimapViewState))(1);
        DAT_EntityState.maxEntityCount = 3000;
        DAT_BuildingsState.maxBuildingsCount = 2000;
        DAT_LandscapeState.maxTreeCount = 2000;
        DAT_UnitsState.maxUnitCount = 2500;
        DAT_TileMapState.currentMoatCount = 16000;
        DAT_TileMapState.maxPitchDitchCount = 4000;
        MACRO_CALL_MEMBER(OpenSHC::Game::GameStateStructures_Func::processPeasantsForBuildings, (&DAT_GameState))();
        DAT_PathFindingState.toggleUpdateSeparateAreaTileMap = 1;
        DAT_TileMapState.field_0x554a30 = 1;
        MACRO_CALL_MEMBER(OpenSHC::Map::WildlifeState_Func::updateWildlife, (&DAT_WildlifeState))();
        MACRO_CALL_MEMBER(OpenSHC::Map::WildlifeState_Func::updateSection1034Info, (&DAT_WildlifeState))();
        MACRO_CALL_MEMBER(OpenSHC::Map::WildlifeState_Func::updateNofFpoints, (&DAT_WildlifeState))();
        if (DAT_GameSynchronyState.isHost) {
            DAT_GameSynchronyState.announcementReceiveTime = timeGetTime();
            DAT_GameSynchronyState.announcementReceivedBool = FALSE;
        }
        DAT_GameSynchronyState.timeSkirmishGameStart = timeGetTime();
        MACRO_CALL_MEMBER(
            OpenSHC::Synchrony::GameSynchronyState_Func::recomputeHashesAndSendResync, (&DAT_GameSynchronyState))(1);
        DAT_GameSynchronyState.DAT_HashCountdown = 1;
        for (int player = 0; player < countof(DAT_GameSynchronyState.DAT_PlayerMatchTimes); ++player) {
            DAT_GameSynchronyState.DAT_PlayerMatchTimes[player] = player;
        }
    }

}
}
