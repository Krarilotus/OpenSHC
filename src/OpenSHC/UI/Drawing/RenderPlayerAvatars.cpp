#include "../Drawing.func.hpp"

#include "OpenSHC/UI/Drawing/TextureRenderCore.func.hpp"
#include "OpenSHC/DE/SHCDE/eGM.hpp"

#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_TextureRenderCoreObject.hpp"

namespace OpenSHC {
namespace UI {

    // FUNCTION: STRONGHOLDCRUSADER 0x004D8AE0
    void Drawing::RenderPlayerAvatars(int playerID, int x, int y)
    {
        int aiCharacter = 0;
        if (DAT_GameSynchronyState.currentPlayerFullIDArray[playerID] == -1) {
            aiCharacter = DAT_GameSynchronyState.currentAIArray[playerID];
        }
        MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::renderGM, (&DAT_TextureRenderCoreObject))(
            OpenSHC::DE::SHCDE::GM_INTERFACE_ICONS2, playerID + 546, x, y);
        if (aiCharacter == 0) {
            if (DAT_GameCore.lordIcons[playerID] == 0) {
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::renderGM,
                    (&DAT_TextureRenderCoreObject))(OpenSHC::DE::SHCDE::GM_INTERFACE_ICONS2, 539, x, y);
            } else if (DAT_GameCore.lordIcons[playerID] == 1) {
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::renderGM,
                    (&DAT_TextureRenderCoreObject))(OpenSHC::DE::SHCDE::GM_INTERFACE_ICONS2, 540, x, y);
            } else if (DAT_TextureRenderCoreObject.bitmapFaceSizes[playerID + 19] > 0) {
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::renderGM,
                    (&DAT_TextureRenderCoreObject))(OpenSHC::DE::SHCDE::GM_INTERFACE_ICONS2, 541, x, y);
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::drawBitmapFace,
                    (&DAT_TextureRenderCoreObject))(playerID + 19, x + 4, y + 4);
            }
        } else {
            MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::renderGM, (&DAT_TextureRenderCoreObject))(
                OpenSHC::DE::SHCDE::GM_INTERFACE_ICONS2, aiCharacter + 522, x, y);
        }
    }

}
}
