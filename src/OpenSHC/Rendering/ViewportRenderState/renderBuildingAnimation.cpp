#include "../ViewportRenderState.func.hpp"

#include "OpenSHC/UI/Drawing/TextureRenderCore.func.hpp"
#include "OpenSHC/Rendering/Enums/ViewportConstants.hpp"

#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_CurrentlyRenderedSpriteID.hpp"
#include "OpenSHC/Globals/DAT_RenderedUnitOwner.hpp"
#include "OpenSHC/Globals/DAT_TextureRenderCoreObject.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"

namespace OpenSHC {
namespace Rendering {

    // FUNCTION: STRONGHOLDCRUSADER 0x004E3870
    void ViewportRenderState::renderBuildingAnimation(
        int buildingID, int screenX, int screenY, int tile, BOOLEnum clipToBuilding)
    {
        if (DAT_BuildingsState.buildings[buildingID].renderAnimation == 0) {
            return;
        }
        if (DAT_BuildingsState.buildings[buildingID].animationFrame == 0) {
            return;
        }
        if (DAT_TileMapState.disableElevationRendering) {
            return;
        }
        if (DAT_BuildingsState.buildings[buildingID].drawBridgeState1 != 0) {
            return;
        }

        if (clipToBuilding) {
            MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::temporarySaveMapSurfaceHeightRangeUnk,
                (&DAT_TextureRenderCoreObject))
            ();
            MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::setMapSurfaceHeightRange,
                (&DAT_TextureRenderCoreObject))
            (screenY - 39 < 0 ? 0 : screenY - 39, Enums::VC_MAP_SURFACE_HEIGHT);
        }

        DAT_RenderedUnitOwner = DAT_BuildingsState.buildings[buildingID].playerColorUnk;
        DAT_CurrentlyRenderedSpriteID = DAT_BuildingsState.buildings[buildingID].spriteID2;
        if (DAT_BuildingsState.buildings[buildingID].renderBlendStrength != 0) {
            MACRO_CALL_MEMBER(
                OpenSHC::UI::Drawing::TextureRenderCore_Func::renderGMWithBlending, (&DAT_TextureRenderCoreObject))
            ((OpenSHC::IO::Graphics::GmID)DAT_CurrentlyRenderedSpriteID,
                DAT_BuildingsState.buildings[buildingID].animationFrame,
                DAT_BuildingsState.buildings[buildingID].spriteOffetX + screenX,
                DAT_BuildingsState.buildings[buildingID].spriteOffetY + screenY,
                DAT_BuildingsState.buildings[buildingID].renderBlendStrength);
        } else {
            MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::renderGM, (&DAT_TextureRenderCoreObject))
            ((OpenSHC::DE::SHCDE::eGM)DAT_CurrentlyRenderedSpriteID,
                DAT_BuildingsState.buildings[buildingID].animationFrame,
                DAT_BuildingsState.buildings[buildingID].spriteOffetX + screenX,
                DAT_BuildingsState.buildings[buildingID].spriteOffetY + screenY);
        }
        if (clipToBuilding) {
            MACRO_CALL_MEMBER(
                OpenSHC::UI::Drawing::TextureRenderCore_Func::restoreMapSurfaceHeightRangeFromTemporaryUnk,
                (&DAT_TextureRenderCoreObject))
            ();
        }
    }

}
}
