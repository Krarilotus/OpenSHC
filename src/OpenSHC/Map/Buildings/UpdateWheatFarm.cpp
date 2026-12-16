#include "../Buildings.func.hpp"

#include "OpenSHC/AI/AICState.func.hpp"
#include "OpenSHC/Game/GameStateStructures.func.hpp"
#include "OpenSHC/Map/Buildings/BuildingsState.func.hpp"
#include "OpenSHC/Game/GameMode.hpp"

#include "OpenSHC/Globals/DAT_AICState.hpp"
#include "OpenSHC/Globals/DAT_BuildingDefinedData.hpp"
#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_CurrentBuildingID.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"

namespace OpenSHC {
namespace Map {

    // growCounter is a signed short (cmp ax, 0x96; jle at JLE0x00416540). The flag frames are signed (jg).
    // FUNCTION: STRONGHOLDCRUSADER 0x00416540
    void Buildings::UpdateWheatFarm()
    {
        int buildingID = DAT_CurrentBuildingID;
        int owner = DAT_BuildingsState.buildings[DAT_CurrentBuildingID].owner;
        DAT_GameState.playerDataArray[owner].countFarms += 1;
        if (DAT_BuildingsState.buildings[buildingID].workers[0] == 0) {
            DAT_GameState.playerDataArray[owner].farmsWithoutWorkers += 1;
        }
        MACRO_CALL_MEMBER(OpenSHC::AI::AICState_Func::addBuildingToTargetableBuildings, (&DAT_AICState))(buildingID);
        MACRO_CALL_MEMBER(OpenSHC::Game::GameStateStructures_Func::addBuildingInRegistry, (&DAT_GameState))(
            DAT_CurrentBuildingID);
        buildingID = DAT_CurrentBuildingID;
        // assignment via a local stack pointer is required for 100% match
        short* renderPtr = &DAT_BuildingsState.buildings[buildingID].renderAnimation;
        *renderPtr = 0;
        DAT_BuildingsState.buildings[buildingID].growCounter += 1;
        if (DAT_BuildingsState.buildings[buildingID].growCounter > 150) {
            DAT_BuildingsState.buildings[buildingID].growCounter = 0;
            MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::growWheat, (&DAT_BuildingsState))(
                buildingID);
        }
        MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::updateWheatFieldTileGraphics,
            (&DAT_BuildingsState))(buildingID);
        if (DAT_GameSynchronyState.currentGameMode != Game::GM_SOLITARY) {
            // assignment via a local stack pointer is required for 100% match
            int* showOverlaysPtr = &DAT_BuildingsState.buildings[buildingID].displayOwnerFlag;
            *showOverlaysPtr = 1;
            DAT_BuildingsState.buildings[buildingID].flagSlot.overlayImage += 1;
            if ((char)DAT_BuildingDefinedData.SharedOverlayAnimationFrames
                    [DAT_BuildingsState.buildings[buildingID].flagSlot.overlayImage / 2]
                <= 0) {
                DAT_BuildingsState.buildings[buildingID].flagSlot.overlayImage = 0;
            }
            DAT_BuildingsState.buildings[buildingID].overlayImageID
                = (char)DAT_BuildingDefinedData.SharedOverlayAnimationFrames
                      [DAT_BuildingsState.buildings[buildingID].flagSlot.overlayImage / 2];
            return;
        }
        DAT_BuildingsState.buildings[buildingID].overlayImageID = 0;
    }

}
}
