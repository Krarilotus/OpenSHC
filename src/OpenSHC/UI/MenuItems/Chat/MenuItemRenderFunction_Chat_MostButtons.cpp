#include "../Chat.func.hpp"

#include "OpenSHC/Synchrony/GameSynchronyState.func.hpp"
#include "OpenSHC/Text/TextManager.func.hpp"
#include "OpenSHC/UI/Drawing/AlphaAndButtonSurface.func.hpp"
#include "OpenSHC/UI/Drawing/PencilRenderCore.func.hpp"
#include "OpenSHC/UI/Drawing/TextureRenderCore.func.hpp"
#include "OpenSHC/DE/SHCDE/eTextSections.hpp"
#include "OpenSHC/Rendering/Colors/ColorsEnum.hpp"
#include "OpenSHC/Rendering/Enums/RenderTarget.hpp"
#include "OpenSHC/Text/TextAlignment.hpp"

#include "OpenSHC/Globals/AlphaAndButtonSurfaceObj.hpp"
#include "OpenSHC/Globals/DAT_BlendingDefinedData.hpp"
#include "OpenSHC/Globals/DAT_ButtonCurrentlyInteracting.hpp"
#include "OpenSHC/Globals/DAT_ButtonUnknownZero.hpp"
#include "OpenSHC/Globals/DAT_ButtonW.hpp"
#include "OpenSHC/Globals/DAT_ButtonX.hpp"
#include "OpenSHC/Globals/DAT_ButtonY.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_PencilRenderCore.hpp"
#include "OpenSHC/Globals/DAT_RenderingDefinedData.hpp"
#include "OpenSHC/Globals/DAT_TextManagerObject.hpp"
#include "OpenSHC/Globals/DAT_TextureRenderCoreObject.hpp"

#include <string.h>

namespace OpenSHC {
namespace UI {
    namespace MenuItems {
        namespace Chat {

            // FUNCTION: STRONGHOLDCRUSADER 0x0047FD50
            void MenuItemRenderFunction_Chat_MostButtons(int buttonID, ...)
            {
                DAT_ButtonUnknownZero = FALSE;
                // a negative button ID is the button of player -buttonID
                if (buttonID < 0) {
                    int const player = -buttonID;
                    if (DAT_GameSynchronyState.currentPlayerFullIDArray[player] != -1) {
                        char name[100];
                        strncpy(name, DAT_GameSynchronyState.DAT_PlayerNames[player], sizeof(name) - 1);
                        name[sizeof(name) - 1] = '\0';
                        int const nameLength = strlen(name);
                        int nameWidth = 0;
                        // cut the name where it gets wider than the 170 pixel button label
                        for (int i = 0; i < nameLength; ++i) {
                            nameWidth += MACRO_CALL_MEMBER(
                                OpenSHC::Text::TextManager_Func::getCharWidth, (&DAT_TextManagerObject))(name[i], 18);
                            if (nameWidth > 170) {
                                name[i] = '\0';
                                break;
                            }
                        }
                        DAT_ButtonCurrentlyInteracting
                            = DAT_GameSynchronyState.DAT_ChatMessageReceiverArray[player] != 0;
                        MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::AlphaAndButtonSurface_Func::renderBasicButton,
                            (&AlphaAndButtonSurfaceObj))(0, OpenSHC::Rendering::Enums::RT_CONTEXT_BASED);
                        // both states draw the name in the player's colour
                        if (!DAT_ButtonCurrentlyInteracting) {
                            MACRO_CALL_MEMBER(
                                OpenSHC::Text::TextManager_Func::renderTextToScreen, (&DAT_TextManagerObject))(name,
                                DAT_ButtonX + 5, DAT_ButtonY + 7, 170,
                                DAT_RenderingDefinedData
                                    .ColorArray[DAT_BlendingDefinedData.PlayerSlotUnitColor[player]],
                                18, FALSE, 0);
                        } else {
                            MACRO_CALL_MEMBER(
                                OpenSHC::Text::TextManager_Func::renderTextToScreen, (&DAT_TextManagerObject))(name,
                                DAT_ButtonX + 5, DAT_ButtonY + 7, 170,
                                DAT_RenderingDefinedData
                                    .ColorArray[DAT_BlendingDefinedData.PlayerSlotUnitColor[player]],
                                18, FALSE, 0);
                        }
                        if (MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::countPlayersInSameTeam,
                                (&DAT_GameSynchronyState))(player)
                            > 1) {
                            // a small bar in the colour of every player of the team
                            int offsetX = 0;
                            for (int teammate = 1; teammate < countof(DAT_GameState.mapAndTime.playerTeams);
                                ++teammate) {
                                if (DAT_GameState.mapAndTime.playerTeams[teammate]
                                    == DAT_GameState.mapAndTime.playerTeams[player]) {
                                    int const left = DAT_ButtonX + offsetX;
                                    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawColorBox,
                                        (&DAT_PencilRenderCore))(left + 4, DAT_ButtonY + 4, left + 12,
                                        DAT_ButtonY + 6,
                                        MACRO_CALL_MEMBER(
                                            OpenSHC::UI::Drawing::TextureRenderCore_Func::transformBGR24ToScreenColor,
                                            (&DAT_TextureRenderCoreObject))(DAT_RenderingDefinedData
                                                .ColorArray[DAT_BlendingDefinedData
                                                        .PlayerSlotUnitColor[teammate]]));
                                    offsetX += 7;
                                }
                            }
                        }
                    } else {
                        DAT_ButtonCurrentlyInteracting = FALSE;
                        DAT_ButtonUnknownZero = TRUE;
                    }
                } else {
                    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::AlphaAndButtonSurface_Func::renderBasicButton,
                        (&AlphaAndButtonSurfaceObj))(0, OpenSHC::Rendering::Enums::RT_CONTEXT_BASED);
                    int const textX = DAT_ButtonX + DAT_ButtonW / 2;
                    int const textY = DAT_ButtonY + 7;
                    if (!DAT_ButtonCurrentlyInteracting) {
                        MACRO_CALL_MEMBER(
                            OpenSHC::Text::TextManager_Func::renderTextToScreen, (&DAT_TextManagerObject))(
                            MACRO_CALL_MEMBER(OpenSHC::Text::TextManager_Func::getTextStringInGroupAtOffset,
                                (&DAT_TextManagerObject))(OpenSHC::DE::SHCDE::TEXT_MULTIPLAYER_CONNECTION, buttonID),
                            textX, textY, OpenSHC::Text::TTA_CENTER, OpenSHC::Rendering::Colors::COL_C2F0EB, 18, FALSE,
                            0);
                    } else {
                        MACRO_CALL_MEMBER(
                            OpenSHC::Text::TextManager_Func::renderTextToScreen, (&DAT_TextManagerObject))(
                            MACRO_CALL_MEMBER(OpenSHC::Text::TextManager_Func::getTextStringInGroupAtOffset,
                                (&DAT_TextManagerObject))(OpenSHC::DE::SHCDE::TEXT_MULTIPLAYER_CONNECTION, buttonID),
                            textX, textY, OpenSHC::Text::TTA_CENTER, OpenSHC::Rendering::Colors::COL_CCFAFF, 18, FALSE,
                            0);
                    }
                }
            }

        }
    }
}
}
