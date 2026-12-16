#include "../Buildings.func.hpp"

#include "OpenSHC/AI/AICState.func.hpp"
#include "OpenSHC/Game/GameStateStructures.func.hpp"

#include "OpenSHC/Globals/DAT_AICState.hpp"
#include "OpenSHC/Globals/DAT_BuildingDefinedData.hpp"
#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_CurrentBuildingID.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"

namespace OpenSHC {
namespace Map {

    // FUNCTION: STRONGHOLDCRUSADER 0x00419370
    void Buildings::UpdateBadBuildingChoppingBlock()
    {
        int const owner = DAT_BuildingsState.buildings[DAT_CurrentBuildingID].owner;
        DAT_BuildingsState.buildings[DAT_CurrentBuildingID].playerColorUnk = 0;
        MACRO_CALL_MEMBER(OpenSHC::AI::AICState_Func::addBuildingToTargetableBuildings, (&DAT_AICState))(
            DAT_CurrentBuildingID);
        MACRO_CALL_MEMBER(OpenSHC::Game::GameStateStructures_Func::addBuildingInRegistry, (&DAT_GameState))(
            DAT_CurrentBuildingID);
        DAT_BuildingsState.buildings[DAT_CurrentBuildingID].renderAnimation = 0;
        DAT_BuildingsState.buildings[DAT_CurrentBuildingID].renderBlendStrength = 0;
        DAT_BuildingsState.buildings[DAT_CurrentBuildingID].animationTickCounter += 1;
        if (DAT_BuildingsState.buildings[DAT_CurrentBuildingID].animationTickCounter > 1) {
            DAT_BuildingsState.buildings[DAT_CurrentBuildingID].animationTickCounter = 0;
            DAT_BuildingsState.buildings[DAT_CurrentBuildingID].displayOwnerFlag
                = DAT_GameState.playerDataArray[owner].fearFactorLevel <= -4;
            DAT_BuildingsState.buildings[DAT_CurrentBuildingID].campgroundVclock += 1;
            DAT_BuildingsState.buildings[DAT_CurrentBuildingID].extraAnimationSprite1
                = (char)DAT_BuildingDefinedData.BadBuildingChoppingBlockAnimationFrames
                      [DAT_BuildingsState.buildings[DAT_CurrentBuildingID].campgroundVclock];
            if (DAT_BuildingsState.buildings[DAT_CurrentBuildingID].extraAnimationSprite1 <= 0) {
                DAT_BuildingsState.buildings[DAT_CurrentBuildingID].campgroundVclock = 0;
                DAT_BuildingsState.buildings[DAT_CurrentBuildingID].extraAnimationSprite1 = 1;
            }
        }
    }

}
}
