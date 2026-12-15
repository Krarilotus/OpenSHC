#include "../Buildings.func.hpp"

#include "OpenSHC/Game/GameStateStructures.func.hpp"
#include "OpenSHC/Map/Buildings/BuildingsState.func.hpp"
#include "OpenSHC/Map/TileMapState.func.hpp"
#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"

#include "OpenSHC/Globals/DAT_BuildingDefinedData.hpp"
#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_CurrentBuildingID.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"

namespace OpenSHC {
namespace Map {

    using OpenSHC::WindowsHelper::Enums::BOOLEnum;

    // FUNCTION: STRONGHOLDCRUSADER 0x0041EDA0
    void Buildings::UpdateTower4()
    {
        MACRO_CALL_MEMBER(OpenSHC::Game::GameStateStructures_Func::addBuildingInRegistry, DAT_GameState::ptr)(
            DAT_CurrentBuildingID::instance);
        DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].renderAnimation = 1;
        DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].displayOwnerFlag = 1;
        DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].extraAnimationSprite1 = 2;
        DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].extraAnimationSprite2 = 0;
        DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].extraAnimationSprite3 = 0;
        DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].extraAnimationSprite4 = 0;
        DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].extraOverlayImage1 = 0;
        DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].extraOverlayImage2 = 122;
        DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].extraOverlayImage3 = 0;
        DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].animationFrame = 0;
        DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].extraOverlayImage5 = 0;
        DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].extraOverlayImage6 = 0;
        DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].extraOverlayImage7 = 0;
        DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].extraOverlayImage8 = 0;
        DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].extraOverlayImage9 = 0;
        DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].flagSlot.overlayImage = 0;
        DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].overlayImageID = 0;
        DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].extraOverlayImage10 = 0;
        DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].someX
            = DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].x + 2;
        DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].someY
            = DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].y + 2;
        DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].buildingProgress += 1;
        if (DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].buildingProgress >= 40) {
            DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].buildingProgress = 0;
            MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::computeBuildingEntranceFlagsForOrientations,
                DAT_BuildingsState::ptr)(DAT_CurrentBuildingID::instance);
        }
        if (MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::hasBuildingExitFlagForOrientation,
                DAT_BuildingsState::ptr)(DAT_CurrentBuildingID::instance)
            != 0) {
            DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].extraAnimationSprite2 = 81;
            DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].animationFrame = 1;
        }
        if (MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::hasBuildingEntranceFlagForOrientation,
                DAT_BuildingsState::ptr)(DAT_CurrentBuildingID::instance)
            != 0) {
            DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].extraAnimationSprite4 = 90;
            DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].animationFrame = 1;
        }
        int damage[8] = { 0 };
        int cracks = 9
            - DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].currentHealth * 9
                / DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].maxHealth;
        if (cracks > 8) {
            cracks = 8;
        }
        if (cracks != 0) {
            // The compiler turns this into a countdown with two running values (seed and seed >> 8)
            for (int i = 0; i < cracks; ++i) {
                damage[((DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].fireRelatedRNG1 >> 8)
                           + i)
                    & 7]
                    = ((DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].fireRelatedRNG1 + i)
                          & 0xf)
                    + 1;
            }
            DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].extraOverlayImage5 = damage[0];
            DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].extraOverlayImage6 = damage[1];
            DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].extraOverlayImage7 = damage[2];
            DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].extraOverlayImage8 = damage[3];
            DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].extraOverlayImage9 = damage[4];
            DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].flagSlot.overlayImage = damage[5];
            DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].overlayImageID = damage[6];
            DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].extraOverlayImage10 = damage[7];
        }
        int i = 0;
        if (DAT_BuildingsState::instance.field_0x18e074 != 0) {
            // Mark the tiles listed for the current map orientation, clear the rest
            do {
                MACRO_CALL_MEMBER(
                    OpenSHC::Map::TileMapState_Func::getBuildingSizeIndexMappingData, DAT_TileMapState::ptr)(i, 6);
                int const tile
                    = DAT_ViewportRenderState::instance
                          .translationMatrix[DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].y
                              + DAT_TileMapState::instance.buildingY]
                          .addXgetTile
                    + DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].x
                    + DAT_TileMapState::instance.buildingX;
                // 0x10 is MD_BATCHED_SPRITES; MiscDisplay.hpp for its name moves UpdateCatapultBuilding, a later member
                // of this unit: 100% -> 99.6%
                DAT_TileMapState::instance.MiscDisplayLayer[tile] &= ~0x10;
                for (int j = 0; j < 8; ++j) {
                    if (DAT_BuildingDefinedData::instance
                            .field_0xa7dc[DAT_TileMapState::instance.mapOrientation / 2 * 8 + j]
                        == i) {
                        // 0x10 is MD_BATCHED_SPRITES; MiscDisplay.hpp for its name moves UpdateCatapultBuilding, a
                        // later member of this unit: 100% -> 99.6%
                        DAT_TileMapState::instance.MiscDisplayLayer[tile] |= 0x10;
                        break;
                    }
                }
                ++i;
            } while (i < DAT_TileMapState::instance.constructionTileCount);
        }
        if (DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].tileScanCountdown > 0) {
            DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].tileScanCountdown -= 1;
            if (DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].tileScanCountdown == 0) {
                i = 0;
                BOOLEnum unitsOnTop = FALSE;
                do {
                    MACRO_CALL_MEMBER(
                        OpenSHC::Map::TileMapState_Func::getBuildingSizeIndexMappingData, DAT_TileMapState::ptr)(i, 6);
                    if (DAT_TileMapState::instance
                            .UnitLayer[DAT_ViewportRenderState::instance
                                           .translationMatrix[DAT_BuildingsState::instance
                                                                  .buildings[DAT_CurrentBuildingID::instance]
                                                                  .y
                                               + DAT_TileMapState::instance.buildingY]
                                           .addXgetTile
                                + DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].x
                                + DAT_TileMapState::instance.buildingX]
                        != 0) {
                        unitsOnTop = TRUE;
                        break;
                    }
                    ++i;
                } while (i < DAT_TileMapState::instance.constructionTileCount);
                DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].hasUnitsOntop = unitsOnTop;
                DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].tileScanCountdown = 100;
            }
        }
        if (DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].hasUnitsOntop != 0) {
            DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].extraOverlayImage3 = 123;
            DAT_BuildingsState::instance.buildings[DAT_CurrentBuildingID::instance].extraOverlayImage2 = 0;
        }
    }

}
}
