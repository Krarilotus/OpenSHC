#include "../Buildings.func.hpp"

#include "OpenSHC/AI/AICState.func.hpp"
#include "OpenSHC/Game/GameStateStructures.func.hpp"
#include "OpenSHC/Map/Buildings/BuildingsState.func.hpp"

#include "OpenSHC/Globals/DAT_AICState.hpp"
#include "OpenSHC/Globals/DAT_BuildingDefinedData.hpp"
#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_CurrentBuildingID.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"

namespace OpenSHC {
namespace Map {

    // FUNCTION: STRONGHOLDCRUSADER 0x004190D0
    void Buildings::UpdateBadBuildingGibbet()
    {
        int owner = DAT_BuildingsState.buildings[DAT_CurrentBuildingID].owner;
        DAT_BuildingsState.buildings[DAT_CurrentBuildingID].playerColorUnk
            = DAT_BuildingsState.buildings[DAT_CurrentBuildingID].fireRelatedRNG1 % 9;
        MACRO_CALL_MEMBER(OpenSHC::AI::AICState_Func::addBuildingToTargetableBuildings, (&DAT_AICState))(
            DAT_CurrentBuildingID);
        MACRO_CALL_MEMBER(OpenSHC::Game::GameStateStructures_Func::addBuildingInRegistry, (&DAT_GameState))(
            DAT_CurrentBuildingID);
        int const buildingID = DAT_CurrentBuildingID;
        // indexing by the global rather than buildingID is required for 100% match
        DAT_BuildingsState.buildings[DAT_CurrentBuildingID].displayOwnerFlag = 0;
        DAT_BuildingsState.buildings[buildingID].renderBlendStrength = 0;
        MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::updateBuildingSignpostCounter,
            (&DAT_BuildingsState))(buildingID, 1);
        short* renderPtr = &DAT_BuildingsState.buildings[buildingID].renderAnimation;
        *renderPtr = DAT_GameState.playerDataArray[owner].fearFactorLevel <= -4;
        DAT_BuildingsState.buildings[buildingID].animationFrame
            = (char)DAT_BuildingDefinedData
                  .BadBuildingGibbetAnimationFrames[DAT_BuildingsState.buildings[buildingID].animationIndex];
        if (DAT_BuildingsState.buildings[buildingID].animationFrame <= 0) {
            DAT_BuildingsState.buildings[buildingID].animationIndex = 0;
            DAT_BuildingsState.buildings[buildingID].animationFrame = 1;
        }
    }

}
}
