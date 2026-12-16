// disable deprecation warnings for strcpy and strcat
#pragma warning(disable : 4996)

#include "../LobbyMenu.func.hpp"

#include "OpenSHC/IO/ResourceManager.func.hpp"
#include "OpenSHC/Input/MouseState.func.hpp"
#include "OpenSHC/Synchrony/GameSynchronyState.func.hpp"
#include "OpenSHC/UI/Drawing.func.hpp"
#include "OpenSHC/UI/Drawing/PencilRenderCore.func.hpp"
#include "OpenSHC/UI/Drawing/TextureRenderCore.func.hpp"
#include "OpenSHC/UI/Helpers.func.hpp"
#include "OpenSHC/UI/MenuItems/LobbyMenu.func.hpp"
#include "OpenSHC/UI/MenuModalComposition.func.hpp"
#include "OpenSHC/AI/AITypeA.hpp"
#include "OpenSHC/DE/SHCDE/eGM.hpp"
#include "OpenSHC/IO/FileResourceType.hpp"
#include "OpenSHC/Rendering/Enums/RenderTarget.hpp"
#include "OpenSHC/Synchrony/GameCommandType.hpp"
#include "OpenSHC/UI/Enums/MenuModalType.hpp"
#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"
#include "OpenSHC/string-macros.hpp"

#include "OpenSHC/Globals/COL_BLACK.hpp"
#include "OpenSHC/Globals/COL_VERY_SOFT_YELLOW.hpp"
#include "OpenSHC/Globals/DAT_00b960dc.hpp"
#include "OpenSHC/Globals/DAT_00b960f4.hpp"
#include "OpenSHC/Globals/DAT_00b960f8.hpp"
#include "OpenSHC/Globals/DAT_ButtonBackgroundBlendStrength.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_MapNameCache.hpp"
#include "OpenSHC/Globals/DAT_MenuModalComposition1.hpp"
#include "OpenSHC/Globals/DAT_MenuTextInputState.hpp"
#include "OpenSHC/Globals/DAT_MouseState.hpp"
#include "OpenSHC/Globals/DAT_PencilRenderCore.hpp"
#include "OpenSHC/Globals/DAT_ResourceManager.hpp"
#include "OpenSHC/Globals/DAT_TextureRenderCoreObject.hpp"
#include "OpenSHC/Globals/DAT_WindowAndDirectDraw.hpp"
#include "OpenSHC/Globals/DWORD_00b95b1c.hpp"
#include "OpenSHC/Globals/INT_00b95958.hpp"
#include "OpenSHC/Globals/INT_00b95b74.hpp"
#include "OpenSHC/Globals/INT_00b95f6c.hpp"
#include "OpenSHC/Globals/INT_00b960f0.hpp"
#include "OpenSHC/Globals/INT_00b960fc.hpp"

namespace OpenSHC {
namespace UI {
    namespace MenuViews {

        using OpenSHC::WindowsHelper::Enums::BOOLEnum;

        // FUNCTION: STRONGHOLDCRUSADER 0x004482F0
        void LobbyMenu::MenuView_LobbyMenu_DoEveryFrame()
        {
            int const now = timeGetTime();
            MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::drawGfxOnFlaggedSurface,
                (&DAT_TextureRenderCoreObject))(0,
                (DAT_WindowAndDirectDraw.resolutionX
                    - DAT_TextureRenderCoreObject.loadedGfxArray[0].width)
                    / 2,
                (DAT_WindowAndDirectDraw.resolutionY
                    - DAT_TextureRenderCoreObject.loadedGfxArray[0].height)
                    / 2);

            // the menu fades in or out over time
            if (DAT_00b960dc != 0 && !DAT_GameSynchronyState.reparseMaps) {
                int const elapsed = now - DWORD_00b95b1c;
                DAT_GameCore.hasMenuRenderedUnk = 1;
                if ((int)DAT_00b960dc < 0) {
                    DAT_ButtonBackgroundBlendStrength += elapsed / -40;
                    if (DAT_ButtonBackgroundBlendStrength <= 0) {
                        DAT_ButtonBackgroundBlendStrength = 0;
                        DAT_00b960dc = 0;
                    }
                } else {
                    DAT_ButtonBackgroundBlendStrength += elapsed / 40;
                    if (DAT_ButtonBackgroundBlendStrength >= 32) {
                        DAT_ButtonBackgroundBlendStrength = 32;
                        DAT_GameCore.menuSwitchDelay = 0;
                    }
                }
            }

            if (!MACRO_CALL(OpenSHC::UI::Helpers_Func::AModalDialogIsActiveButIsNotQuitting)()) {
                DAT_TextureRenderCoreObject.drawBufferChoiceValue = OpenSHC::Rendering::Enums::RT_SCREEN_MENU;
                MACRO_CALL_MEMBER(
                    OpenSHC::UI::Drawing::PencilRenderCore_Func::drawBorderedBoxWithCustomBlendedBackground,
                    (&DAT_PencilRenderCore))(DAT_WindowAndDirectDraw.mainMenuBorderWidth + 10,
                    DAT_WindowAndDirectDraw.mainMenuBorderHeight + 5, 552, 216,
                    DAT_ButtonBackgroundBlendStrength);
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawBlendedBlackBox,
                    (&DAT_PencilRenderCore))(DAT_WindowAndDirectDraw.mainMenuBorderWidth + 15,
                    DAT_WindowAndDirectDraw.mainMenuBorderHeight + 10,
                    DAT_WindowAndDirectDraw.mainMenuBorderWidth + 557,
                    DAT_WindowAndDirectDraw.mainMenuBorderHeight + 216,
                    (DAT_ButtonBackgroundBlendStrength - 32) * 16 / 32 + 32);
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawBlendedBlackBox,
                    (&DAT_PencilRenderCore))(DAT_WindowAndDirectDraw.mainMenuBorderWidth + 10,
                    DAT_WindowAndDirectDraw.mainMenuBorderHeight + 227,
                    DAT_WindowAndDirectDraw.mainMenuBorderWidth + 370,
                    DAT_WindowAndDirectDraw.mainMenuBorderHeight + 403,
                    (DAT_ButtonBackgroundBlendStrength - 32) * 16 / 32 + 32);
                if (DAT_ButtonBackgroundBlendStrength == 0) {
                    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawBorderBox,
                        (&DAT_PencilRenderCore))(DAT_WindowAndDirectDraw.mainMenuBorderWidth + 10,
                        DAT_WindowAndDirectDraw.mainMenuBorderHeight + 227,
                        DAT_WindowAndDirectDraw.mainMenuBorderWidth + 370,
                        DAT_WindowAndDirectDraw.mainMenuBorderHeight + 403,
                        COL_VERY_SOFT_YELLOW.shortValue);
                }
                DAT_TextureRenderCoreObject.drawBufferChoiceValue = OpenSHC::Rendering::Enums::RT_MAP_GAME;

                int const left = DAT_WindowAndDirectDraw.mainMenuBorderWidth + 564;
                int const right = DAT_WindowAndDirectDraw.mainMenuBorderWidth + 784;
                int const top = DAT_WindowAndDirectDraw.mainMenuBorderHeight + 351;
                int const bottom = DAT_WindowAndDirectDraw.mainMenuBorderHeight + 532;
                MACRO_CALL_MEMBER(
                    OpenSHC::UI::Drawing::PencilRenderCore_Func::drawBlendedBlackBox, (&DAT_PencilRenderCore))(
                    left, top, right - 20, bottom, (DAT_ButtonBackgroundBlendStrength - 32) * 16 / 32 + 32);
                if (DAT_00b960dc == 0) {
                    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawLine, (&DAT_PencilRenderCore))(
                        left - 1, top - 1, right + 1, top - 1, COL_VERY_SOFT_YELLOW.shortValue);
                    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawLine, (&DAT_PencilRenderCore))(
                        left - 1, bottom + 1, right + 1, bottom + 1, COL_VERY_SOFT_YELLOW.shortValue);
                    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawLine, (&DAT_PencilRenderCore))(
                        left - 1, top + 20, right + 1, top + 20, COL_VERY_SOFT_YELLOW.shortValue);
                    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawLine, (&DAT_PencilRenderCore))(
                        left - 1, top, left - 1, bottom, COL_VERY_SOFT_YELLOW.shortValue);
                    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawLine, (&DAT_PencilRenderCore))(
                        right + 1, top, right + 1, bottom, COL_VERY_SOFT_YELLOW.shortValue);
                    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawLine, (&DAT_PencilRenderCore))(
                        right - 20, top, right - 20, bottom, COL_VERY_SOFT_YELLOW.shortValue);
                    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawLine, (&DAT_PencilRenderCore))(
                        right - 19, bottom - 20, right, bottom - 20, COL_VERY_SOFT_YELLOW.shortValue);
                }
            }

            // sending the map to the other players: when every file is closed and nobody still asks, reparse
            if (DAT_GameSynchronyState.DAT_MapFileReceivingState == 1) {
                BOOLEnum finished = TRUE;
                for (int player = 1; player < countof(DAT_GameSynchronyState.mapSendingFileHandles);
                    ++player) {
                    if (DAT_GameSynchronyState.mapSendingFileHandles[player] != NULL) {
                        finished = FALSE;
                        if (DAT_GameSynchronyState.currentPlayerFullIDArray[player] != -1
                            && DAT_GameSynchronyState.mapTransferStatePerPlayer[player] == 1
                            && DAT_GameSynchronyState.mapSendRequestStatePerPlayer[player] != 1) {
                            DAT_GameSynchronyState.DAT_GameCommandParam0
                                = DAT_GameSynchronyState.mapTransferTicksPerPlayer[player];
                            DAT_GameSynchronyState.mapTransferTicksPerPlayer[player]++;
                            DAT_GameSynchronyState.DAT_GameCommandParam1 = player;
                            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::queueCommand,
                                (&DAT_GameSynchronyState))((OpenSHC::Synchrony::GameCommandType)106);
                        }
                    }
                }
                if (finished) {
                    for (int player = 1; player < countof(DAT_GameSynchronyState.currentPlayerFullIDArray);
                        ++player) {
                        if (DAT_GameSynchronyState.currentPlayerFullIDArray[player] != -1
                            && DAT_GameSynchronyState.mapTransferStatePerPlayer[player] == 1
                            && DAT_GameSynchronyState.mapSendRequestStatePerPlayer[player] == 1) {
                            finished = FALSE;
                        }
                    }
                    if (finished) {
                        MACRO_CALL_MEMBER(OpenSHC::UI::MenuModalComposition_Func::activateModalDialog,
                            (&DAT_MenuModalComposition1))(OpenSHC::UI::Enums::MMT_NONE, FALSE);
                        DAT_GameSynchronyState.DAT_MapFileReceivingState = 0;
                        DAT_GameSynchronyState.reparseMaps = TRUE;
                    }
                }
            }

            // the faces go out one part at a time, more slowly with more than four players
            int interval = 250;
            if (MACRO_CALL_MEMBER(
                    OpenSHC::Synchrony::GameSynchronyState_Func::countActiveHumanPlayers, (&DAT_GameSynchronyState))()
                > 4) {
                interval = 375;
            }
            if (now - INT_00b960f0 > interval) {
                INT_00b960f0 = now;
                DAT_GameSynchronyState.DAT_GameCommandParam0 = DAT_00b960f8;
                DAT_GameSynchronyState.DAT_GameCommandParam1
                    = DAT_GameSynchronyState.currentPlayerSlotID;
                MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::queueCommand,
                    (&DAT_GameSynchronyState))(OpenSHC::Synchrony::GCT_UPDATE_LOBBY_FACE_BITMAPSPECIALTRANSMITLOGIC);
                DAT_00b960f8++;
                if ((int)DAT_00b960f8 >= 66) {
                    DAT_00b960f8 = 0;
                }
            }

            if (DAT_MenuTextInputState.currentModalDialog == OpenSHC::UI::Enums::MMT_NO_MENU) {
                if (now - INT_00b960fc > 30000) {
                    INT_00b960fc = now;
                    if (DAT_GameSynchronyState.isHost) {
                        DAT_GameSynchronyState.DAT_GameCommandParam0 = 0;
                        MACRO_CALL_MEMBER(
                            OpenSHC::Synchrony::GameSynchronyState_Func::queueCommand, (&DAT_GameSynchronyState))(
                            OpenSHC::Synchrony::GCT_TRIGGER_LOBBY_PLAYER_INFORMATION_REFRESH);
                    } else if (INT_00b95958 == 0) {
                        MACRO_CALL(OpenSHC::UI::Drawing_Func::DisplayMapDescriptionAndAllocatePlayersToSlots)();
                    }
                }

                if (DAT_GameSynchronyState.reparseMaps) {
                    int const playerCount
                        = MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::countOccupiedPlayerSlots,
                            (&DAT_GameSynchronyState))();
                    DAT_MouseState.waitCursorToggle = 1;
                    MACRO_CALL(OpenSHC::UI::Helpers_Func::SetCursorDependingOnProgramState)();
                    DAT_GameSynchronyState.reparseMaps = FALSE;
                    MACRO_CALL_MEMBER(
                        OpenSHC::IO::ResourceManager_Func::mapNames_syncLoadedMapNames, (&DAT_ResourceManager))();
                    if (DAT_GameSynchronyState.DAT_MapSelectionRelativeSelected != -1) {
                        strcpy(DAT_MapNameCache,
                            MACRO_CALL_MEMBER(OpenSHC::IO::ResourceManager_Func::mapNames_getLoadedMapNameForIndex,
                                (&DAT_ResourceManager))(DAT_MenuTextInputState
                                    .DAT_ArrayOfMapIndices[DAT_GameSynchronyState.DAT_MapSelectionScrollOffset
                                        + DAT_GameSynchronyState.DAT_MapSelectionRelativeSelected]));
                    } else {
                        DAT_MapNameCache[0] = '\0';
                    }

                    // every map a skirmish can use goes into the list, and to the other players when hosting
                    int mapCount = 0;
                    for (int mapID = 0; mapID < DAT_ResourceManager.mapFileCounter; ++mapID) {
                        char fileName[1008];
                        strcpy(fileName,
                            MACRO_CALL_MEMBER(OpenSHC::IO::ResourceManager_Func::mapNames_getLoadedMapNameForIndex,
                                (&DAT_ResourceManager))(mapID));
                        // ".map"
                        strcat(fileName, S__MAP_005A2294);
                        MACRO_CALL_MEMBER(OpenSHC::IO::ResourceManager_Func::resolveResourceFileName,
                            (&DAT_ResourceManager))(OpenSHC::IO::FRT_MAPS, fileName);
                        MACRO_CALL_MEMBER(OpenSHC::IO::ResourceManager_Func::loadMapMetaByID, (&DAT_ResourceManager))(
                            mapID);
                        INT_00b95b74 = 0;
                        DAT_00b960f4 = 0;
                        if (DAT_GameCore.mapType == 1 && DAT_GameCore.mapPlayerCount >= 2) {
                            DAT_MenuTextInputState.DAT_ArrayOfMapIndices[mapCount] = mapID;
                            if (DAT_GameCore.mapU4Int0_2 != 0) {
                                DAT_GameCore.mapPlayerCount--;
                            }
                            DAT_GameSynchronyState.mapPlayerCountArray[mapID]
                                = DAT_GameCore.mapPlayerCount;
                            DAT_GameSynchronyState.mapBalanceArray[mapID]
                                = DAT_GameCore.savedMapBalance;
                            DAT_GameSynchronyState.mapU4Int0_2Array[mapID]
                                = DAT_GameCore.mapU4Int0_2;
                            if (DAT_GameCore.mapPlayerCount >= playerCount) {
                                DAT_GameSynchronyState.unknownMapRelatedReceivedDataArray[mapID] = 1;
                            } else {
                                DAT_GameSynchronyState.unknownMapRelatedReceivedDataArray[mapID] = -1;
                            }
                            DAT_GameSynchronyState.DAT_GameCommandParam0 = mapID;
                            if (DAT_GameSynchronyState.isHost) {
                                MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::queueCommand,
                                    (&DAT_GameSynchronyState))(OpenSHC::Synchrony::GCT_LOAD_MAP_HEADER);
                            }
                            ++mapCount;
                        }
                    }

                    DAT_GameCore.descriptionUseStringTable = TRUE;
                    DAT_GameCore.mapDescUseStringTable = 1;
                    DAT_GameCore.descriptionStringTableIndex = 0;
                    DAT_GameCore.mapDescUseStringTableIndex = 0;
                    DAT_MouseState.waitCursorToggle = 0;
                    DAT_GameSynchronyState.DAT_MapSelectionTotalNumber = mapCount;
                    if (DAT_GameSynchronyState.DAT_MapSelectionRelativeSelected == -1) {
                        DAT_GameSynchronyState.DAT_MapSelectionScrollOffset = 0;
                        // -1 is stored again although just compared (dropping the store loses the match)
                        DAT_GameSynchronyState.DAT_MapSelectionRelativeSelected = -1;
                    }
                    if (mapCount != 0) {
                        if (DAT_GameSynchronyState.DAT_MapSelectionRelativeSelected == -1) {
                            DAT_GameSynchronyState.DAT_MapSelectionRelativeSelected = 0;
                        }
                        MenuModalTypeInt const openDialog = DAT_MenuModalComposition1.activeModalDialogID;
                        DAT_MenuModalComposition1.activeModalDialogID = OpenSHC::UI::Enums::MMT_NONE;
                        MACRO_CALL(
                            OpenSHC::UI::MenuItems::LobbyMenu_Func::MenuItemActionHandler_LobbyMenu_MapSelectHeader)(
                            -(int)DAT_GameSynchronyState.lobbyMapSortOrder);

                        // the selected map has too few places: take the next one that fits, wrapping round the list
                        if (DAT_GameSynchronyState.mapPlayerCountArray[DAT_MenuTextInputState
                                    .DAT_ArrayOfMapIndices[DAT_GameSynchronyState.DAT_MapSelectionScrollOffset
                                        + DAT_GameSynchronyState.DAT_MapSelectionRelativeSelected]]
                            < playerCount) {
                            // the searches share the block at found (a found index or helpers lose the match)
                            int index;
                            for (index = DAT_GameSynchronyState.DAT_MapSelectionScrollOffset
                                    + DAT_GameSynchronyState.DAT_MapSelectionRelativeSelected;
                                index < DAT_GameSynchronyState.DAT_MapSelectionTotalNumber; ++index) {
                                if (DAT_GameSynchronyState.mapPlayerCountArray
                                        [DAT_MenuTextInputState.DAT_ArrayOfMapIndices[index]]
                                    >= playerCount) {
                                    // to the shared block (the match needs the goto)
                                    goto found;
                                }
                            }
                            for (index = 0; index < DAT_GameSynchronyState.DAT_MapSelectionScrollOffset
                                    + DAT_GameSynchronyState.DAT_MapSelectionRelativeSelected;
                                ++index) {
                                if (DAT_GameSynchronyState.mapPlayerCountArray
                                        [DAT_MenuTextInputState.DAT_ArrayOfMapIndices[index]]
                                    >= playerCount) {
                                    // to the shared block (the match needs the goto)
                                    goto found;
                                }
                            }
                            // no map fits: past the shared block (the match needs the goto)
                            goto select;
                        found:
                            DAT_GameSynchronyState.DAT_MapSelectionRelativeSelected
                                = index - DAT_GameSynchronyState.DAT_MapSelectionScrollOffset;
                            if (DAT_GameSynchronyState.DAT_MapSelectionRelativeSelected < 0) {
                                DAT_GameSynchronyState.DAT_MapSelectionScrollOffset
                                    += DAT_GameSynchronyState.DAT_MapSelectionRelativeSelected;
                                DAT_GameSynchronyState.DAT_MapSelectionRelativeSelected = 0;
                            } else if (DAT_GameSynchronyState.DAT_MapSelectionRelativeSelected > 7) {
                                DAT_GameSynchronyState.DAT_MapSelectionScrollOffset
                                    += DAT_GameSynchronyState.DAT_MapSelectionRelativeSelected - 7;
                                DAT_GameSynchronyState.DAT_MapSelectionRelativeSelected = 7;
                            }
                        }
                    select:
                        MACRO_CALL(
                            OpenSHC::UI::MenuItems::LobbyMenu_Func::MenuItemActionHandler_LobbyMenu_MapSelectTable)(
                            DAT_GameSynchronyState.DAT_MapSelectionRelativeSelected);
                        if (!DAT_GameSynchronyState.isHost) {
                            MACRO_CALL(OpenSHC::UI::Drawing_Func::DisplayMapDescriptionAndAllocatePlayersToSlots)();
                        }
                        DAT_MenuModalComposition1.activeModalDialogID = openDialog;
                    }
                    DAT_GameSynchronyState.skirmishRelated1 = -1;
                    DWORD_00b95b1c = timeGetTime();
                }

                if (DAT_GameSynchronyState.mapExistenceAckCountdown != 0) {
                    DAT_GameSynchronyState.mapExistenceAckCountdown--;
                }
            }

            MACRO_CALL_MEMBER(
                OpenSHC::Synchrony::GameSynchronyState_Func::compareGameVersions, (&DAT_GameSynchronyState))();
            if (DAT_MenuModalComposition1.activeModalDialogID != OpenSHC::UI::Enums::MMT_NONE) {
                return;
            }

            // the box of the players' faces
            INT_00b95f6c = 0;
            int const left = DAT_WindowAndDirectDraw.mainMenuBorderWidth + 383;
            int const top = DAT_WindowAndDirectDraw.mainMenuBorderHeight + 350;
            int const right = DAT_WindowAndDirectDraw.mainMenuBorderWidth + 548;
            int const bottom = DAT_WindowAndDirectDraw.mainMenuBorderHeight + 425;
            MACRO_CALL_MEMBER(
                OpenSHC::UI::Drawing::PencilRenderCore_Func::drawBlendedBlackBox, (&DAT_PencilRenderCore))(
                left, top, right, bottom, (DAT_ButtonBackgroundBlendStrength - 32) * 16 / 32 + 32);
            if (DAT_00b960dc == 0) {
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawLine, (&DAT_PencilRenderCore))(
                    left - 1, top - 1, right + 1, top - 1, COL_VERY_SOFT_YELLOW.shortValue);
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawLine, (&DAT_PencilRenderCore))(
                    left - 1, bottom + 1, right + 1, bottom + 1, COL_VERY_SOFT_YELLOW.shortValue);
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawLine, (&DAT_PencilRenderCore))(
                    left - 1, top, left - 1, bottom, COL_VERY_SOFT_YELLOW.shortValue);
                MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawLine, (&DAT_PencilRenderCore))(
                    right + 1, top, right + 1, bottom, COL_VERY_SOFT_YELLOW.shortValue);
            }
            if (MACRO_CALL_MEMBER(OpenSHC::Input::MouseState_Func::isMouseInsideBox, (&DAT_MouseState))(
                    left, top, right - left, bottom - top)) {
                INT_00b95f6c = 1;
            }
            if (DAT_00b960dc != 0) {
                return;
            }

            DAT_TextureRenderCoreObject.drawBufferChoiceValue = OpenSHC::Rendering::Enums::RT_SCREEN_MENU;
            int const firstX = left + 5;
            int x = firstX;
            int y = top + 1;
            int occupied = 0;
            for (int player = 1; player < countof(DAT_GameSynchronyState.currentPlayerFullIDArray);
                ++player) {
                if (DAT_GameSynchronyState.currentPlayerFullIDArray[player] != -1
                    || DAT_GameSynchronyState.currentAIArray[player] != OpenSHC::AI::AITA_NULL) {
                    ++occupied;
                }
            }

            // two rows of four; a single row sits lower
            if (occupied <= 4) {
                y += 19;
            }
            // the step to the next face is written in both arms (one copy after them loses the match)
            int drawn = 0;
            for (int player = 1; player < countof(DAT_GameSynchronyState.currentPlayerFullIDArray);
                ++player) {
                if (DAT_GameSynchronyState.currentPlayerFullIDArray[player] != -1) {
                    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::renderGM,
                        (&DAT_TextureRenderCoreObject))(OpenSHC::DE::SHCDE::GM_INTERFACE_ICONS2, player + 718, x, y);
                    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::renderFacesSmallUnk,
                        (&DAT_TextureRenderCoreObject))(player + 19, x + 2, y + 2);
                    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawBorderBox,
                        (&DAT_PencilRenderCore))(x, y, x + 35, y + 35, COL_BLACK.shortValue);
                    ++drawn;
                    x += 40;
                    if (drawn == 4) {
                        x = firstX;
                        y += 38;
                    }
                } else if (DAT_GameSynchronyState.currentAIArray[player] != OpenSHC::AI::AITA_NULL) {
                    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::renderGM,
                        (&DAT_TextureRenderCoreObject))(OpenSHC::DE::SHCDE::GM_INTERFACE_ICONS2, player + 718, x, y);
                    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::renderGM,
                        (&DAT_TextureRenderCoreObject))(OpenSHC::DE::SHCDE::GM_INTERFACE_ICONS2,
                        DAT_GameSynchronyState.currentAIArray[player] + 700, x, y);
                    ++drawn;
                    x += 40;
                    if (drawn == 4) {
                        x = firstX;
                        y += 38;
                    }
                }
            }
            DAT_TextureRenderCoreObject.drawBufferChoiceValue = OpenSHC::Rendering::Enums::RT_MAP_GAME;
        }

    }
}
}
