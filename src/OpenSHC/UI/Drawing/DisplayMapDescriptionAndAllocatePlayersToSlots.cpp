// disable deprecation warnings for strcpy and strcat
#pragma warning(disable : 4996)

#include "../Drawing.func.hpp"

#include "OpenSHC/IO/FilePackager.func.hpp"
#include "OpenSHC/IO/ResourceManager.func.hpp"
#include "OpenSHC/Synchrony.func.hpp"
#include "OpenSHC/Synchrony/GameSynchronyState.func.hpp"
#include "OpenSHC/Text/FontSizeClass.func.hpp"
#include "OpenSHC/Text/TextManager.func.hpp"
#include "OpenSHC/UI/MenuItems/LobbyMenu.func.hpp"
#include "OpenSHC/DE/SHCDE/eTextSections.hpp"
#include "OpenSHC/IO/FileResourceType.hpp"
#include "OpenSHC/Synchrony/GameCommandType.hpp"
#include "OpenSHC/string-macros.hpp"

#include "OpenSHC/Globals/DAT_00b960f4.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_ResourceManager.hpp"
#include "OpenSHC/Globals/DAT_TextManagerObject.hpp"
#include "OpenSHC/Globals/FilePackagerObj.hpp"
#include "OpenSHC/Globals/INT_00b95958.hpp"
#include "OpenSHC/Globals/INT_00b95ab8.hpp"
#include "OpenSHC/Globals/INT_00b95b74.hpp"
#include "OpenSHC/Globals/INT_00b960b0.hpp"

namespace OpenSHC {
namespace UI {

    // FUNCTION: STRONGHOLDCRUSADER 0x004410D0
    void Drawing::DisplayMapDescriptionAndAllocatePlayersToSlots()
    {
        // both read up front, the scroll offset first: the plain sum loads them the other way round
        int const scrollOffset = DAT_GameSynchronyState.DAT_MapSelectionScrollOffset;
        int const relativeSelected = DAT_GameSynchronyState.DAT_MapSelectionRelativeSelected;
        if (relativeSelected + scrollOffset >= 0
            || (!DAT_GameSynchronyState.isHost && strlen(DAT_GameSynchronyState.mapName) != 0)) {
            char mapFileName[1008];
            strcpy(mapFileName, DAT_GameSynchronyState.mapName);
            // ".map"
            strcat(mapFileName, S__MAP_005A2294);
            MACRO_CALL_MEMBER(OpenSHC::IO::ResourceManager_Func::resolveResourceFileName, (&DAT_ResourceManager))(
                OpenSHC::IO::FRT_MAPS, mapFileName);
            MACRO_CALL_MEMBER(OpenSHC::IO::FilePackager_Func::readMapHeader, (&FilePackagerObj))(TRUE);
            INT_00b95958 = 1;
            INT_00b95b74 = 0;
            DAT_00b960f4 = -19;
            if (DAT_GameCore.mapDescUseStringTable == 0) {
                INT_00b95b74 = MACRO_CALL_MEMBER(OpenSHC::Text::FontSizeClass_Func::renderMultilineTextUnk,
                    &DAT_TextManagerObject.fontSizeClassArray[19])(
                    DAT_GameCore.mapDescription, 0, 0, 345, 0, 0, 1);
            } else if (DAT_GameCore.mapDescUseStringTableIndex != 0) {
                INT_00b95b74 = MACRO_CALL_MEMBER(OpenSHC::Text::FontSizeClass_Func::renderMultilineTextUnk,
                    &DAT_TextManagerObject.fontSizeClassArray[19])(
                    MACRO_CALL_MEMBER(
                        OpenSHC::Text::TextManager_Func::getTextStringInGroupAtOffset, (&DAT_TextManagerObject))(
                        OpenSHC::DE::SHCDE::TEXT_MAP_NAMES, DAT_GameCore.mapDescUseStringTableIndex),
                    0, 0, 345, 0, 0, 1);
            }
            if (DAT_GameSynchronyState.isHost
                && (INT_00b960b0
                        != DAT_GameSynchronyState.DAT_MapSelectionRelativeSelected
                            + DAT_GameSynchronyState.DAT_MapSelectionScrollOffset
                    || INT_00b95ab8 != 0)) {
                INT_00b960b0 = DAT_GameSynchronyState.DAT_MapSelectionRelativeSelected
                    + DAT_GameSynchronyState.DAT_MapSelectionScrollOffset;
                memset(DAT_GameSynchronyState.playerPositionsArray, -10,
                    sizeof(DAT_GameSynchronyState.playerPositionsArray));
                for (int playerID = 1; playerID < 9; ++playerID) {
                    if (DAT_GameSynchronyState.currentPlayerFullIDArray[playerID] != -1
                        || DAT_GameSynchronyState.currentAIArray[playerID] != 0) {
                        MACRO_CALL(OpenSHC::UI::MenuItems::LobbyMenu_Func::PutPlayerIntoRandomSlot)(playerID);
                    }
                }
                MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::queueCommand,
                    (&DAT_GameSynchronyState))(OpenSHC::Synchrony::GCT_HOST_ANNOUNCE_TEAMS_AND_POSITIONS);
            }
        }
        INT_00b95ab8 = 0;
    }

}
}
