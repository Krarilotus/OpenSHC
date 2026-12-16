#include "../Global.func.hpp"

#include "OpenSHC/AI/AICState.func.hpp"
#include "OpenSHC/Audio/SFX/SFXState.func.hpp"
#include "OpenSHC/Audio/mss/SoundSystem.func.hpp"
#include "OpenSHC/Game/GameCore.func.hpp"
#include "OpenSHC/Game/GameStateStructures.func.hpp"
#include "OpenSHC/Input/MouseState.func.hpp"
#include "OpenSHC/Map/MapPropertiesState.func.hpp"
#include "OpenSHC/Map/TileMapState.func.hpp"
#include "OpenSHC/Map/Units/TribesState.func.hpp"
#include "OpenSHC/Map/Units/UnitsState.func.hpp"
#include "OpenSHC/Rendering.func.hpp"
#include "OpenSHC/Rendering/ViewportRenderState.func.hpp"
#include "OpenSHC/Synchrony/GameSynchronyState.func.hpp"
#include "OpenSHC/Text/TextEditorState.func.hpp"
#include "OpenSHC/Text/UserTextHandler.func.hpp"
#include "OpenSHC/UI/DisplayElements.func.hpp"
#include "OpenSHC/UI/Drawing/AlphaAndButtonSurface.func.hpp"
#include "OpenSHC/UI/Drawing/WindowAndDirectDraw.func.hpp"
#include "OpenSHC/UI/Helpers.func.hpp"
#include "OpenSHC/UI/MenuItems/General.func.hpp"
#include "OpenSHC/UI/MenuItems/IdentityOptions.func.hpp"
#include "OpenSHC/UI/MenuItems/NewEventCondition.func.hpp"
#include "OpenSHC/UI/MenuModalComposition.func.hpp"
#include "OpenSHC/UI/MenuTextInputState.func.hpp"
#include "OpenSHC/UI/Tutorial.func.hpp"
#include "OpenSHC/Coordinates/XYPairShort.hpp"
#include "OpenSHC/Game/GameMode.hpp"
#include "OpenSHC/Game/GameMode2.hpp"
#include "OpenSHC/Game/Player/Enums/BuildingEntryInfoEnum.hpp"
#include "OpenSHC/Input/Mouse/MouseClickInteraction.hpp"
#include "OpenSHC/Map/Buildings/BuildingType.hpp"
#include "OpenSHC/Map/MapType2.hpp"
#include "OpenSHC/Map/MappersEnum.hpp"
#include "OpenSHC/Map/Units/UnitLogicState.hpp"
#include "OpenSHC/Map/Units/UnitType.hpp"
#include "OpenSHC/Synchrony/GameCommandType.hpp"
#include "OpenSHC/Text/TextArrayIndexType.hpp"
#include "OpenSHC/UI/Enums/BuildingsAndStatusMenuTabType.hpp"
#include "OpenSHC/UI/Enums/DisplayElementID.hpp"
#include "OpenSHC/UI/Enums/MenuModalType.hpp"
#include "OpenSHC/UI/Enums/MenuViewType.hpp"
#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"

#include "OpenSHC/Globals/AlphaAndButtonSurfaceObj.hpp"
#include "OpenSHC/Globals/DAT_00df5538.hpp"
#include "OpenSHC/Globals/DAT_AICState.hpp"
#include "OpenSHC/Globals/DAT_BinkControlState.hpp"
#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_CheatCodeStringTrackerIndex.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_InsertKeyState.hpp"
#include "OpenSHC/Globals/DAT_MapPropertiesState.hpp"
#include "OpenSHC/Globals/DAT_MenuModalComposition1.hpp"
#include "OpenSHC/Globals/DAT_MenuTextInputState.hpp"
#include "OpenSHC/Globals/DAT_ModifierKeyState.hpp"
#include "OpenSHC/Globals/DAT_MouseState.hpp"
#include "OpenSHC/Globals/DAT_SFXState.hpp"
#include "OpenSHC/Globals/DAT_ScrollingHandler.hpp"
#include "OpenSHC/Globals/DAT_ShortcutDefinedData.hpp"
#include "OpenSHC/Globals/DAT_SoundSystemState.hpp"
#include "OpenSHC/Globals/DAT_TextEditorState.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_TribesState.hpp"
#include "OpenSHC/Globals/DAT_UIDragDropDefinedData.hpp"
#include "OpenSHC/Globals/DAT_UnitsState.hpp"
#include "OpenSHC/Globals/DAT_UserTextHandlerState.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"
#include "OpenSHC/Globals/DAT_WindowAndDirectDraw.hpp"
#include "OpenSHC/Globals/MSVC_SecurityCookie.hpp"

#ifndef WM_MOUSEWHEEL
#define WM_MOUSEWHEEL 0x020A // WinUser.h gates this behind _WIN32_WINNT >= 0x0400
#endif

namespace OpenSHC {

using Coordinates::XYPairShort;
using Game::GameMode;
using Game::GameMode2;
using Input::Mouse::MouseClickInteraction;
using Map::MappersEnum;
using Map::MapType2;
using Map::Buildings::BuildingType;
using Map::Units::UnitLogicState;
using Map::Units::UnitType;
using Synchrony::GameCommandType;
using Text::TextArrayIndexType;
using UI::Enums::BuildingsAndStatusMenuTabType;
using UI::Enums::DisplayElementID;
using UI::Enums::MenuModalType;
using UI::Enums::MenuViewType;
using WindowsHelper::Enums::BOOLEnum;

/*
  This is the WindowProc   LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
  https://docs.microsoft.com/en-us/previous-versions/windows/desktop/legacy/ms633573(v=vs.85)      It handles input and
  is in theory the main communication point with the OS. SHC however also   gathers input data using other C functions.
  - TheRedDaemon   decompilerscript: committed: 2025-01-30 21:57:43.216000
 */
// FUNCTION: STRONGHOLDCRUSADER 0x004B2AE0
LRESULT __stdcall Global::WindowMsgProcessingFunc(HWND windowHandle, UINT message, WPARAM wParam, LPARAM lParam)
{
    // declared ahead of their first assignment: folding them in changes the code (each one measured)
    short _activation;
    BOOLEnum _restore;
    BOOL _paintInGameMenuCheck;
    int _newIndex;
    int _tutorialStep;
    BOOL _spaceIngameMenuCheck;
    uint _newMapRotation;
    BOOL _leftKeyIngameMenuCheck;
    char* _pCurrentText;
    BOOL _enterIngameMenuCheck;
    BOOL _escInIngameMenu;
    LRESULT result;
    BOOLEnum _akeyIngameMenuCheck;
    BOOLEnum inGameMenu;
    BOOLEnum shortcutTaken;
    BOOL _screenshotInGameMenuCheck;
    BOOL _cheatInGameMenuCheck1;
    BOOL _tauntInGameMenuCheck;
    BOOLEnum _fkeyIngameMenuCheck;
    int _textLength;
    int tries;
    int lordID;
    uint rotation;
    int _screenOffset;
    int _textIndex;
    HBINK* _hBinkPtr;
    int signpostID;
    int lordUnitID;
    int attempt;
    int shortcutKey;
    PAINTSTRUCT _paintstruct;
    int _currentSelectionID;
    int _armoryCtrl;
    uint _buildingID;
    int _barracksCtrl;
    int* _pGold;
    int _lordID;
    int _playerLordUID;
    int _lordUID;
    int _cheatCharIndex;
    ushort _buildingX;
    ushort _buildingY;
    MouseClickInteraction _clickType;
    XYPairShort _tile;
    int const _currentPlayerSlotID = DAT_GameSynchronyState.currentPlayerSlotID;
    switch (message) {
    case WM_CREATE:
    case WM_MOVE:
        if (DAT_WindowAndDirectDraw.runGameAsExclusiveFullscreen)
            break;
        DAT_WindowAndDirectDraw.windowMoveEventBlitCountdown = 10;
    // WM_SIZE ends in WM_MOVE's tail, the block the original shares
    reinitWindow:
        MACRO_CALL_MEMBER(UI::Drawing::WindowAndDirectDraw_Func::reinitWindow, (&DAT_WindowAndDirectDraw))();
        /*
          The following three calls fill the RECT structure with coords that describe   the client in screen
          coordinates.
         */
        GetClientRect(windowHandle, &DAT_WindowAndDirectDraw.clientOnScreenCoords);
        ClientToScreen(
            windowHandle, (LPPOINT)((int)((tagPOINT*)&DAT_WindowAndDirectDraw.clientOnScreenCoords)));
        ClientToScreen(
            windowHandle, (LPPOINT)((int)((tagPOINT*)&DAT_WindowAndDirectDraw.clientOnScreenCoords.right)));
        break;
    case WM_SIZE:
        if (DAT_WindowAndDirectDraw.runGameAsExclusiveFullscreen) {
            SetRect(&DAT_WindowAndDirectDraw.clientOnScreenCoords, 0, 0, GetSystemMetrics(SM_CXSCREEN),
                GetSystemMetrics(SM_CYSCREEN));
            break;
        }
        goto reinitWindow;
    case WM_ACTIVATEAPP:
        _activation = (short)wParam;
        if (_activation == 1) {
            DAT_WindowAndDirectDraw.gameFocused = TRUE;
        } else if (_activation == 2) {
            DAT_WindowAndDirectDraw.gameFocused = TRUE;
        } else if (!_activation) {
            /*
              app is being deactivated
             */
            DAT_WindowAndDirectDraw.gameFocused = FALSE;
            DAT_WindowAndDirectDraw.isNotProcessingInputEvents = TRUE;
            MACRO_CALL_MEMBER(Audio::MSS::SoundSystem_Func::endSpeechSoundStreams, (&DAT_SoundSystemState))();
        }
        if ((DAT_WindowAndDirectDraw.isNotProcessingInputEvents)
            && (DAT_WindowAndDirectDraw.gameFocused)) {
            /*
              restore everything
             */
            _restore = MACRO_CALL_MEMBER(
                UI::Drawing::WindowAndDirectDraw_Func::restoreDXSurfaces, (&DAT_WindowAndDirectDraw))();
            if (_restore) {
                /*
                  Restoring DirectX succeeded
                 */
                MACRO_CALL_MEMBER(UI::Drawing::WindowAndDirectDraw_Func::reinitWindow, (&DAT_WindowAndDirectDraw))();
            }
            MACRO_CALL_MEMBER(Input::MouseState_Func::resetMouseState2, (&DAT_MouseState))();
            MACRO_CALL_MEMBER(Input::MouseState_Func::storeXYAndResetMouseState, (&DAT_MouseState))();
        }
        DAT_WindowAndDirectDraw.unk_resetViewportRelated = 1;
        break;
    case WM_DISPLAYCHANGE:
        DAT_WindowAndDirectDraw.depthBitsPerPixel = wParam;
        DAT_WindowAndDirectDraw.screenHorizontalResolutionInPixels = (ushort)lParam;
        DAT_WindowAndDirectDraw.screenVerticalResolutionInPixels = (uint)lParam >> 0x10;
        break;
    case WM_SETFOCUS:
        MACRO_CALL_MEMBER(Audio::MSS::SoundSystem_Func::resumeAudioSample, (&DAT_SoundSystemState))();
        _hBinkPtr = DAT_BinkControlState.binkObjPtrArray;
        do {
            if (*_hBinkPtr != (HBINK)0) {
                BinkPause(*_hBinkPtr, 0);
            }
            _hBinkPtr++;
        } while ((int)_hBinkPtr < (int)(DAT_BinkControlState.binkObjPtrArray
                     + countof(DAT_BinkControlState.binkObjPtrArray)));
        break;
    case WM_KILLFOCUS:
        MACRO_CALL_MEMBER(Audio::MSS::SoundSystem_Func::pauseAudioSample, (&DAT_SoundSystemState))();
        _hBinkPtr = DAT_BinkControlState.binkObjPtrArray;
        do {
            if (*_hBinkPtr != (HBINK)0) {
                BinkPause(*_hBinkPtr, 1);
            }
            _hBinkPtr++;
        } while ((int)_hBinkPtr < (int)(DAT_BinkControlState.binkObjPtrArray
                     + countof(DAT_BinkControlState.binkObjPtrArray)));
        break;
    case WM_CLOSE:
    case WM_QUIT:
        DAT_WindowAndDirectDraw.postWindowCloseMessage = 3;
        break;
    case WM_PAINT:
        BeginPaint(windowHandle, &_paintstruct);
        EndPaint(windowHandle, &_paintstruct);
        _paintInGameMenuCheck = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))();
        if (!_paintInGameMenuCheck) {
            DAT_WindowAndDirectDraw.unk_resetViewportRelated = 2;
            MACRO_CALL_MEMBER(UI::Drawing::WindowAndDirectDraw_Func::renderBltAndFlip, (&DAT_WindowAndDirectDraw))(1);
        }
        DAT_WindowAndDirectDraw.unk_resetViewportRelated = 2;
        DAT_UIDragDropDefinedData.MenuView_TriggerInitial = TRUE;
        break;
    case WM_DESTROY:
        DAT_WindowAndDirectDraw.postWindowCloseMessage = 3;
        DAT_WindowAndDirectDraw.windowHandle = (HWND__*)0;
        PostQuitMessage(0);
        break;
    case WM_KEYDOWN:
        /*
          cheat mode activation check
         */
        /*
          assuming WM_KEYDOWN
         */
        DAT_ModifierKeyState.keyDownUnk = 1;
        if ((((DAT_GameCore.currentMenuViewType == UI::Enums::MVT_MAIN_MENU)
                 && (DAT_ModifierKeyState.ctrl))
                && (!DAT_GameCore.cheatModeFlag))
            && (wParam
                == (byte)DAT_ShortcutDefinedData.cheatCode[DAT_CheatCodeStringTrackerIndex])) {
            _newIndex = DAT_CheatCodeStringTrackerIndex + 1;
            _cheatCharIndex = DAT_CheatCodeStringTrackerIndex + 1;
            DAT_CheatCodeStringTrackerIndex = _newIndex;
            if (DAT_ShortcutDefinedData.cheatCode[_cheatCharIndex] == '\0') {
                DAT_GameCore.cheatModeFlag = TRUE;
            }
        } else {
            DAT_CheatCodeStringTrackerIndex = 0;
        }
        switch (wParam) {
        case VK_SPACE:
            /*
              VK_SPACE
             */
            if (!(lParam & 0x40000000U)) {
                if (DAT_GameCore.gameMode_2 == Game::GM_CRUSADER_TUTORIAL) {
                    _tutorialStep = MACRO_CALL(OpenSHC::UI::Tutorial_Func::GetCurrentTutorialStep)();
                    if (_tutorialStep >= 29) {
                        MACRO_CALL_MEMBER(Map::TileMapState_Func::toggleFlatView, (&DAT_TileMapState))(
                            DAT_TileMapState.flatViewToggleValue1 ^ 1);
                    }
                } else {
                    _spaceIngameMenuCheck
                        = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))();
                    if ((_spaceIngameMenuCheck)
                        && (DAT_MenuModalComposition1.activeModalDialogID == UI::Enums::MMT_NONE)) {
                        MACRO_CALL_MEMBER(Map::TileMapState_Func::toggleFlatView, (&DAT_TileMapState))(
                            DAT_TileMapState.flatViewToggleValue1 ^ 1);
                    }
                }
            }
            break;
        case VK_TAB:
            /*
              VK_TAB
             */
            if (!(lParam & 0x40000000U)) {
                MACRO_CALL_MEMBER(Game::GameCore_Func::hideOrUnhideUI, (&DAT_GameCore))();
            }
            break;
        case VK_RIGHT:
            /*
              VK_RIGHT
             */
            MACRO_CALL_MEMBER(Text::UserTextHandler_Func::handleRightKey, (&DAT_UserTextHandlerState))();
            inGameMenu = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))();
            if ((((!inGameMenu) || (DAT_MenuModalComposition1.activeModalDialogID != UI::Enums::MMT_NONE))
                    || (!DAT_ModifierKeyState.ctrl))
                || (DAT_MouseState.rightClickState)) {
                if ((DAT_GameCore.gameMode_2 != Game::GM_SKIRMISH_AND_MULTIPLAYER)
                    || (DAT_MenuModalComposition1.activeModalDialogID != UI::Enums::MMT_CHAT)) {
                    DAT_ScrollingHandler.rightKeyDown_0x18 = TRUE;
                }
                MACRO_CALL_MEMBER(
                    Text::UserTextHandler_Func::handleCharacterIntoInputBuffer, (&DAT_UserTextHandlerState))(243);
            } else {
                _newMapRotation = (DAT_TileMapState.mapOrientation + 6) % 8;
                MACRO_CALL_MEMBER(Map::TileMapState_Func::setMapRotation, (&DAT_TileMapState))(_newMapRotation);
                MACRO_CALL_MEMBER(
                    Text::UserTextHandler_Func::handleCharacterIntoInputBuffer, (&DAT_UserTextHandlerState))(243);
            }
            break;
        case VK_LEFT:
            /*
              VK_LEFT
             */
            MACRO_CALL_MEMBER(Text::UserTextHandler_Func::handleLeftKey, (&DAT_UserTextHandlerState))();
            _leftKeyIngameMenuCheck
                = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))();
            if ((((!_leftKeyIngameMenuCheck)
                     || (DAT_MenuModalComposition1.activeModalDialogID != UI::Enums::MMT_NONE))
                    || (!DAT_ModifierKeyState.ctrl))
                || (DAT_MouseState.rightClickState)) {
                if ((DAT_GameCore.gameMode_2 != Game::GM_SKIRMISH_AND_MULTIPLAYER)
                    || (DAT_MenuModalComposition1.activeModalDialogID != UI::Enums::MMT_CHAT)) {
                    DAT_ScrollingHandler.leftKeyDown_0x1c = TRUE;
                }
                MACRO_CALL_MEMBER(
                    Text::UserTextHandler_Func::handleCharacterIntoInputBuffer, (&DAT_UserTextHandlerState))(242);
            } else {
                rotation = (DAT_TileMapState.mapOrientation + 2) % 8;
                MACRO_CALL_MEMBER(Map::TileMapState_Func::setMapRotation, (&DAT_TileMapState))(rotation);
                MACRO_CALL_MEMBER(
                    Text::UserTextHandler_Func::handleCharacterIntoInputBuffer, (&DAT_UserTextHandlerState))(242);
            }
            break;
        case VK_DOWN:
            /*
              VK_DOWN
             */
            inGameMenu = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))();
            if (((!inGameMenu) || (DAT_MenuModalComposition1.activeModalDialogID != UI::Enums::MMT_NONE))
                || ((!DAT_ModifierKeyState.ctrl || (DAT_MouseState.rightClickState)))) {
                if ((DAT_GameCore.gameMode_2 != Game::GM_SKIRMISH_AND_MULTIPLAYER)
                    || (DAT_MenuModalComposition1.activeModalDialogID != UI::Enums::MMT_CHAT)) {
                    DAT_ScrollingHandler.downKeyDown_0x20 = TRUE;
                }
                MACRO_CALL_MEMBER(
                    Text::UserTextHandler_Func::handleCharacterIntoInputBuffer, (&DAT_UserTextHandlerState))(245);
            } else {
                MACRO_CALL_MEMBER(Map::TileMapState_Func::triggerLoweredView, (&DAT_TileMapState))(3);
                DAT_ModifierKeyState.downArrow = 1;
                MACRO_CALL_MEMBER(
                    Text::UserTextHandler_Func::handleCharacterIntoInputBuffer, (&DAT_UserTextHandlerState))(245);
            }
            break;
        case VK_UP:
            /*
              VK_UP
             */
            inGameMenu = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))();
            if (((inGameMenu) && (DAT_MenuModalComposition1.activeModalDialogID == UI::Enums::MMT_NONE))
                && ((DAT_ModifierKeyState.ctrl && (!DAT_MouseState.rightClickState)))) {
                /*
                  zoom
                 */
                if (DAT_ViewportRenderState.viewportState.isZoomedOutUnk) {
                    MACRO_CALL_MEMBER(
                        Rendering::ViewportRenderState_Func::resetupViewport, (&DAT_ViewportRenderState))(0);
                } else {
                    MACRO_CALL_MEMBER(
                        Rendering::ViewportRenderState_Func::resetupViewport, (&DAT_ViewportRenderState))(1);
                }
                DAT_WindowAndDirectDraw.unk_resetViewportRelated = 2;
                DAT_UIDragDropDefinedData.MenuView_TriggerInitial = TRUE;
            }
            if ((DAT_GameCore.gameMode_2 != Game::GM_SKIRMISH_AND_MULTIPLAYER)
                || (DAT_MenuModalComposition1.activeModalDialogID != UI::Enums::MMT_CHAT)) {
                DAT_ScrollingHandler.upKeyDown_0x24 = TRUE;
            }
            MACRO_CALL_MEMBER(
                Text::UserTextHandler_Func::handleCharacterIntoInputBuffer, (&DAT_UserTextHandlerState))(244);
            break;
        case VK_INSERT:
            /*
              VK_INSERT
             */
            DAT_InsertKeyState.insert ^= 1;
            break;
        case VK_DELETE:
            /*
              VK_DELETE
             */
            MACRO_CALL_MEMBER(Text::UserTextHandler_Func::handleDeleteKey, (&DAT_UserTextHandlerState))();
            MACRO_CALL_MEMBER(
                Text::UserTextHandler_Func::handleCharacterIntoInputBuffer, (&DAT_UserTextHandlerState))(249);
            break;
        case VK_BACK:
            /*
              VK_BACK (Backspace)
             */
            MACRO_CALL_MEMBER(Text::UserTextHandler_Func::handleBackspace, (&DAT_UserTextHandlerState))();
            MACRO_CALL_MEMBER(
                Text::UserTextHandler_Func::handleCharacterIntoInputBuffer, (&DAT_UserTextHandlerState))(248);
            break;
        case VK_PRIOR:
            /*
              VK_PRIOR (Page Up)
             */
            MACRO_CALL_MEMBER(
                Text::UserTextHandler_Func::handleCharacterIntoInputBuffer, (&DAT_UserTextHandlerState))(250);
            break;
        case VK_NEXT:
            /*
              VK_NEXT (Page Down)
             */
            MACRO_CALL_MEMBER(
                Text::UserTextHandler_Func::handleCharacterIntoInputBuffer, (&DAT_UserTextHandlerState))(251);
            break;
        case VK_RETURN:
            /*
              VK_RETURN
             */
            MACRO_CALL_MEMBER(Text::UserTextHandler_Func::handleReturnKey, (&DAT_UserTextHandlerState))();
            MACRO_CALL_MEMBER(
                Text::UserTextHandler_Func::handleCharacterIntoInputBuffer, (&DAT_UserTextHandlerState))(241);
            if ((((DAT_GameCore.gameMode_2 == Game::GM_SKIRMISH_AND_MULTIPLAYER)
                     && (DAT_MenuModalComposition1.activeModalDialogID == UI::Enums::MMT_CHAT))
                    && (DAT_GameSynchronyState.currentGameMode != Game::GM_SKIRMISH_SINGLE_PLAYER))
                || (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_LOBBY_MENU)) {
                if (DAT_UserTextHandlerState.textArrayIndex == ((TextArrayIndexType)4)) {
                    _pCurrentText = MACRO_CALL_MEMBER(
                        Text::UserTextHandler_Func::getCurrentText, (&DAT_UserTextHandlerState))();
                    _textLength = strlen(_pCurrentText);
                    for (_textIndex = 0; _textIndex < _textLength; _textIndex++) {
                        if (_pCurrentText[_textIndex] != ' ') {
                            DAT_GameSynchronyState.DAT_ChatTauntOrMessage = 0;
                            MACRO_CALL_MEMBER(Synchrony::GameSynchronyState_Func::queueCommand,
                                (&DAT_GameSynchronyState))(Synchrony::GCT_TAUNT_OR_CHAT);
                            MACRO_CALL_MEMBER(
                                Text::UserTextHandler_Func::clearTextAndCursor, (&DAT_UserTextHandlerState))();
                            if (DAT_GameCore.currentMenuViewType != UI::Enums::MVT_LOBBY_MENU) {
                                MACRO_CALL_MEMBER(UI::MenuModalComposition_Func::activateModalDialog,
                                    (&DAT_MenuModalComposition1))(UI::Enums::MMT_NONE, FALSE);
                            }
                            break;
                        }
                    }
                }
            } else if (((DAT_GameCore.gameMode_2 == Game::GM_SKIRMISH_AND_MULTIPLAYER)
                           && (DAT_MenuModalComposition1.activeModalDialogID == UI::Enums::MMT_NONE))
                && (_enterIngameMenuCheck
                    = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))(),
                    _enterIngameMenuCheck != 0)) {
                if (DAT_GameSynchronyState.currentGameMode == Game::GM_SKIRMISH_SINGLE_PLAYER) {
                    MACRO_CALL_MEMBER(UI::MenuModalComposition_Func::activateModalDialog,
                        (&DAT_MenuModalComposition1))(UI::Enums::MMT_ALLIES, FALSE);
                } else {
                    MACRO_CALL_MEMBER(UI::MenuModalComposition_Func::activateModalDialog,
                        (&DAT_MenuModalComposition1))(UI::Enums::MMT_CHAT, FALSE);
                    DAT_UserTextHandlerState.allowUserTextInput = 0;
                    MACRO_CALL_MEMBER(Text::UserTextHandler_Func::resetToTextIndex, (&DAT_UserTextHandlerState))(4);
                    MACRO_CALL_MEMBER(Text::UserTextHandler_Func::clearTextAndCursor, (&DAT_UserTextHandlerState))();
                }
            } else if (DAT_MenuModalComposition1.activeModalDialogID == UI::Enums::MMT_IDENTITY_OPTIONS) {
                MACRO_CALL(UI::MenuItems::IdentityOptions_Func::MenuItemActionHandler_IdentityOptions_Confirm)(17);
            }
            break;
        case VK_HOME:
            /*
              VK_HOME
             */
            MACRO_CALL_MEMBER(Text::UserTextHandler_Func::resetCursorToStart, (&DAT_UserTextHandlerState))();
            MACRO_CALL_MEMBER(
                Text::UserTextHandler_Func::handleCharacterIntoInputBuffer, (&DAT_UserTextHandlerState))(246);
            break;
        case VK_END:
            /*
              VK_END
             */
            MACRO_CALL_MEMBER(Text::UserTextHandler_Func::moveCursorToEnd, (&DAT_UserTextHandlerState))();
            MACRO_CALL_MEMBER(
                Text::UserTextHandler_Func::handleCharacterIntoInputBuffer, (&DAT_UserTextHandlerState))(247);
            break;
        case VK_F1:
            /*
              VK_F1
             */
            if (DAT_ModifierKeyState.shift) {
                if (((((DAT_GameSynchronyState.currentGameMode != Game::GM_SOLITARY)
                          || (DAT_GameState
                                  .playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                                  .playerDeathRelated
                              == 0))
                         && (DAT_GameCore.gameMode_2 != Game::GM_EDITOR))
                        && (((((DAT_GameCore.gameMode_2 != Game::GM_SIEGE_THAT
                                   && (DAT_MenuTextInputState.currentModalDialog == UI::Enums::MMT_NO_MENU))
                                  && ((DAT_GameCore.currentMenuViewType == UI::Enums::MVT_BUILD_MENU
                                      || (DAT_GameCore.currentMenuViewType
                                          == UI::Enums::MVT_BUILDING_AND_STATUS_MENU))))
                                 && ((DAT_GameSynchronyState.currentGameMode == Game::GM_SOLITARY
                                     || (DAT_GameSynchronyState.isHost))))
                            && (!DAT_GameCore.field_0x6c))))
                    && (DAT_GameCore.gameMode_2 != Game::GM_CRUSADER_TUTORIAL)) {
                    MACRO_CALL_MEMBER(UI::MenuTextInputState_Func::loadOrSaveGame, (&DAT_MenuTextInputState))(10);
                }
                break;
            }
            goto functionKeys;
        case VK_F2:
            /*
              VK_F2
             */
            if (DAT_ModifierKeyState.shift) {
                if ((((DAT_GameSynchronyState.currentGameMode != Game::GM_SOLITARY)
                         || (DAT_GameState
                                 .playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                                 .playerDeathRelated
                             == 0))
                        && ((DAT_GameCore.gameMode_2 != Game::GM_EDITOR
                            && ((DAT_GameCore.gameMode_2 != Game::GM_SIEGE_THAT
                                && (DAT_MenuTextInputState.currentModalDialog == UI::Enums::MMT_NO_MENU))))))
                    && ((DAT_GameCore.currentMenuViewType == UI::Enums::MVT_BUILD_MENU
                        || (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_BUILDING_AND_STATUS_MENU)))) {
                    if (DAT_GameSynchronyState.currentGameMode == Game::GM_SOLITARY) {
                        if ((!DAT_GameCore.field_0x6c)
                            && (DAT_GameCore.gameMode_2 != Game::GM_CRUSADER_TUTORIAL)) {
                            MACRO_CALL_MEMBER(UI::MenuTextInputState_Func::loadOrSaveGame, (&DAT_MenuTextInputState))(
                                9);
                        }
                    } else if (DAT_GameSynchronyState.currentGameMode == Game::GM_SKIRMISH_SINGLE_PLAYER) {
                        MACRO_CALL_MEMBER(UI::MenuTextInputState_Func::loadOrSaveGame, (&DAT_MenuTextInputState))(9);
                    }
                }
                break;
            }
            goto functionKeys;
        case VK_ESCAPE:
            /*
              ESC
             */
            if ((lParam & 0x40000000U))
                break;
            if ((DAT_GameCore.currentMenuViewType == UI::Enums::MVT_UNKNOWN_26_CAMPAIGN_RELATEDUnk)
                || (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_INTRO_VIDEO)) {
                MACRO_CALL_MEMBER(Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                    UI::Enums::MVT_GAME_START_ENTER_NAME, 0);
                goto handledReturn;
            }
            if (DAT_MenuModalComposition1.activeModalDialogID == UI::Enums::MMT_QUIT_DIALOG) {
                if (DAT_MenuTextInputState.DAT_MenuOptionsActionParameter == 47)
                    goto handledReturn;
            } else {
                if (DAT_MenuModalComposition1.activeModalDialogID == UI::Enums::MMT_ONLINE_VOTE_QUIT_GAME) {
                    DAT_GameSynchronyState.DAT_GameCommandParam0 = 1;
                    /*
                      Escape ally switching
                     */
                    MACRO_CALL_MEMBER(Synchrony::GameSynchronyState_Func::queueCommand, (&DAT_GameSynchronyState))(
                        Synchrony::GCT_SEND_QUIT_GAME_VOTE);
                    goto closeModalDialog;
                }
                if (DAT_MenuModalComposition1.activeModalDialogID == UI::Enums::MMT_NEW_EVENT_CONDITION) {
                    MACRO_CALL(UI::MenuItems::NewEventCondition_Func::MenuItemActionHandler_NewEventCondition_Main)(37);
                    result = 0;
                    ;
                    return result;
                }
                if ((DAT_MenuModalComposition1.activeModalDialogID == UI::Enums::MMT_CHAT)
                    || (DAT_MenuModalComposition1.activeModalDialogID
                        == UI::Enums::MMT_SKIRMISH_CONNECTION_OPTIONS))
                    goto closeModalDialog;
            }
            if (DAT_MenuTextInputState.currentModalDialog != UI::Enums::MMT_NO_MENU) {
                if (DAT_MenuModalComposition1.activeModalDialogID == UI::Enums::MMT_QUIT_DIALOG) {
                    if (DAT_MenuTextInputState.DAT_MenuOptionsActionParameter == 2000) {
                        DAT_GameSynchronyState.DAT_GameCommandParam0 = 1;
                        MACRO_CALL_MEMBER(Synchrony::GameSynchronyState_Func::queueCommand,
                            (&DAT_GameSynchronyState))(Synchrony::GCT_START_OR_STOP_SEND_MAP_FILEUnk);
                    }
                } else if (DAT_MenuModalComposition1.activeModalDialogID == UI::Enums::MMT_IDENTITY_OPTIONS) {
                    MACRO_CALL(UI::MenuItems::IdentityOptions_Func::MenuItemActionHandler_IdentityOptions_Confirm)(17);
                    result = 0;
                    ;
                    return result;
                }
                MACRO_CALL_MEMBER(UI::MenuTextInputState_Func::popModalDialog, (&DAT_MenuTextInputState))();
                result = 0;
                ;
                return result;
            }
            if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_UNUSED_HELP_TEXT_EDITOR) {
                MACRO_CALL_MEMBER(Text::TextEditorState_Func::openUnusedHelpTextEditorDialog, (&DAT_TextEditorState))(
                    -1);
                result = 0;
                ;
                return result;
            }
            if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_CREDITS) {
                MACRO_CALL_MEMBER(
                    Text::TextEditorState_Func::closeHelpDialogAndReturnToMenu, (&DAT_TextEditorState))();
            } else {
                if ((DAT_TextEditorState.helpDialogVariant)
                    && (DAT_GameCore.currentMenuViewType != UI::Enums::MVT_SCENARIO_DESCRIPTION)) {
                    MACRO_CALL_MEMBER(
                        Text::TextEditorState_Func::closeHelpDialogAndReturnToMenu, (&DAT_TextEditorState))();
                    result = 0;
                    ;
                    return result;
                }
                if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_SELECT_CRUSADE)
                    goto toMainMenu;
                if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_MAP_EDITOR_LANDSCAPING) {
                    MACRO_CALL_MEMBER(UI::MenuModalComposition_Func::activateModalDialog,
                        (&DAT_MenuModalComposition1))(UI::Enums::MMT_NONE, FALSE);
                // the map editor menus share this switch to the properties view, as in the original
                toEditorProperties:
                    MACRO_CALL_MEMBER(Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                        UI::Enums::MVT_MAP_EDITOR_PROPERTIES, 0);
                    result = 0;
                    ;
                    return result;
                }
                _escInIngameMenu = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))();
                if (_escInIngameMenu) {
                    if (DAT_GameCore.gameMode_2 != Game::GM_EDITOR) {
                        if (DAT_GameCore.gameMode_2 == Game::GM_SIEGE_THAT) {
                            MACRO_CALL_MEMBER(Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                                UI::Enums::MVT_UNUSED_CREATE_SIEGE, 0);
                            result = 0;
                            ;
                            return result;
                        }
                        if (DAT_GameCore.specialMultiplayerState) {
                            MACRO_CALL_MEMBER(
                                Synchrony::GameSynchronyState_Func::disconnectDPlay, (&DAT_GameSynchronyState))();
                            DAT_WindowAndDirectDraw.postWindowCloseMessage = 1;
                            result = 0;
                            ;
                            return result;
                        }
                        if (((DAT_GameCore.menuSwitchDelay == -1)
                                || (DAT_GameCore.menuViewToSwitchTo == UI::Enums::MVT_BUILD_MENU))
                            || (DAT_GameCore.menuViewToSwitchTo == UI::Enums::MVT_BUILDING_AND_STATUS_MENU)) {
                            MACRO_CALL_MEMBER(UI::MenuTextInputState_Func::activateModalDialogAndClearText,
                                (&DAT_MenuTextInputState))(UI::Enums::MMT_PAUSE_MENU);
                            result = 0;
                            ;
                            return result;
                        }
                        goto handledReturn;
                    }
                    goto toEditorProperties;
                }
                if ((DAT_GameCore.currentMenuViewType == UI::Enums::MVT_MP_CONNECTION)
                    || (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_LOBBY_MENU)) {
                    MACRO_CALL_MEMBER(UI::MenuModalComposition_Func::activateModalDialog,
                        (&DAT_MenuModalComposition1))(UI::Enums::MMT_NONE, FALSE);
                    MACRO_CALL_MEMBER(
                        Synchrony::GameSynchronyState_Func::disconnectDPlay, (&DAT_GameSynchronyState))();
                    MACRO_CALL_MEMBER(Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                        UI::Enums::MVT_MAIN_MENU, 0);
                    result = 0;
                    ;
                    return result;
                }
                if (DAT_GameCore.currentMenuViewType != UI::Enums::MVT_SINGLEPLAYER_MAP_CHOICE) {
                    if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_GAME_START_ENTER_NAME)
                        goto handledReturn;
                    if (((DAT_GameCore.currentMenuViewType != UI::Enums::MVT_HISTORIC_CAMPAIGN_SELECT)
                            && (DAT_GameCore.currentMenuViewType
                                != UI::Enums::MVT_UNUSED_ECONOMIC_GAMETYPE_SELECT))
                        && (DAT_GameCore.currentMenuViewType != UI::Enums::MVT_CUSTOM_SCENARIOS)) {
                        if (DAT_GameCore.currentMenuViewType
                            == (UI::Enums::MVT_UNUSED_HELP_TEXT_EDITOR | UI::Enums::MVT_UNUSED_OLD_TITLE_MENU)) {
                            if (DAT_MenuModalComposition1.activeModalDialogID == UI::Enums::MMT_NONE) {
                                MACRO_CALL_MEMBER(Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                                    UI::Enums::MVT_INTRO_LOGOS, 0);
                                result = 0;
                                ;
                                return result;
                            }
                            MACRO_CALL_MEMBER(UI::MenuModalComposition_Func::activateModalDialog,
                                (&DAT_MenuModalComposition1))(UI::Enums::MMT_NONE, FALSE);
                            result = 0;
                            ;
                            return result;
                        }
                        if (DAT_GameCore.currentMenuViewType == ((MenuViewType)24)) {
                            MACRO_CALL_MEMBER(UI::MenuModalComposition_Func::activateModalDialog,
                                (&DAT_MenuModalComposition1))(UI::Enums::MMT_NONE, FALSE);
                            MACRO_CALL_MEMBER(Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                                (UI::Enums::MenuViewType)(UI::Enums::MVT_UNUSED_HELP_TEXT_EDITOR
                                    | UI::Enums::MVT_UNUSED_OLD_TITLE_MENU),
                                0);
                            result = 0;
                            ;
                            return result;
                        }
                        if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_MAP_EDITOR_PROPERTIES) {
                        // the quit vote and the chat dialogs share this close, as in the original
                        closeModalDialog:
                            MACRO_CALL_MEMBER(UI::MenuModalComposition_Func::activateModalDialog,
                                (&DAT_MenuModalComposition1))(UI::Enums::MMT_NONE, FALSE);
                            result = 0;
                            ;
                            return result;
                        }
                        if ((DAT_GameCore.currentMenuViewType != UI::Enums::MVT_HISTORIC_MISSION_SELECT)
                            && (DAT_GameCore.currentMenuViewType
                                != UI::Enums::MVT_UNUSED_ECONOMIC_MISSION_SELECTUnk)) {
                            if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_NEW_MAP_MAPTYPE) {
                                MACRO_CALL_MEMBER(UI::MenuModalComposition_Func::activateModalDialog,
                                    (&DAT_MenuModalComposition1))(UI::Enums::MMT_NONE, FALSE);
                                MACRO_CALL_MEMBER(Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                                    UI::Enums::MVT_CUSTOM_SCENARIOS, 0);
                                result = 0;
                                ;
                                return result;
                            }
                            if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_NEW_MAP_MAPSIZE) {
                                MACRO_CALL_MEMBER(UI::MenuModalComposition_Func::activateModalDialog,
                                    (&DAT_MenuModalComposition1))(UI::Enums::MMT_NONE, FALSE);
                                MACRO_CALL_MEMBER(Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                                    UI::Enums::MVT_NEW_MAP_MAPTYPE, 0);
                                result = 0;
                                ;
                                return result;
                            }
                            if (DAT_GameCore.currentMenuViewType
                                == UI::Enums::MVT_UNUSED_CHOOSE_AVAILABLE_KEEPS) {
                                MACRO_CALL_MEMBER(UI::MenuModalComposition_Func::activateModalDialog,
                                    (&DAT_MenuModalComposition1))(UI::Enums::MMT_NONE, FALSE);
                                MACRO_CALL_MEMBER(Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                                    UI::Enums::MVT_NEW_MAP_MAPSIZE, 0);
                                result = 0;
                                ;
                                return result;
                            }
                            if ((((((DAT_GameCore.currentMenuViewType
                                        != UI::Enums::MVT_UNUSED_SOME_MISSION_STARTUnk)
                                       && (DAT_GameCore.currentMenuViewType
                                           != UI::Enums::MVT_UNKNOWN_26_CAMPAIGN_RELATEDUnk))
                                      && (DAT_GameCore.currentMenuViewType
                                          != UI::Enums::MVT_UNKNOWN_27_CAMPAIGNUnk))
                                     && ((DAT_GameCore.currentMenuViewType
                                             != UI::Enums::MVT_SCENARIO_DESCRIPTION
                                         && (DAT_GameCore.currentMenuViewType
                                             != UI::Enums::MVT_MISSION_FINISHED_TRANSITION))))
                                    && (DAT_GameCore.currentMenuViewType != UI::Enums::MVT_GAME_LOSTUnk))
                                && (DAT_GameCore.currentMenuViewType != UI::Enums::MVT_EDIT_SCENARIO)) {
                                if (DAT_GameCore.currentMenuViewType
                                    == UI::Enums::MVT_HISTORIC_CAMPAIGN_INTRO) {
                                    MACRO_CALL_MEMBER(Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                                        UI::Enums::MVT_HISTORIC_MISSION_PICTURE, 0);
                                    MACRO_CALL_MEMBER(Audio::MSS::SoundSystem_Func::endSpeechStreamsAndResetLoopFlags,
                                        (&DAT_SoundSystemState))();
                                    result = 0;
                                    ;
                                    return result;
                                }
                                if ((DAT_GameCore.currentMenuViewType
                                        == UI::Enums::MVT_HISTORIC_MISSION_PICTURE)
                                    || (DAT_GameCore.currentMenuViewType
                                        == UI::Enums::MVT_HISTORIC_MISSION_INTRO)) {
                                    MACRO_CALL_MEMBER(Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                                        UI::Enums::MVT_SCENARIO_DESCRIPTION, 0);
                                    MACRO_CALL_MEMBER(Audio::MSS::SoundSystem_Func::endSpeechStreamsAndResetLoopFlags,
                                        (&DAT_SoundSystemState))();
                                    result = 0;
                                    ;
                                    return result;
                                }
                                if (DAT_GameCore.currentMenuViewType
                                    == UI::Enums::MVT_UNUSED_CHOOSE_GAME_TYPE) {
                                    MACRO_CALL_MEMBER(Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                                        UI::Enums::MVT_NEW_MAP_MAPSIZE, 0);
                                    result = 0;
                                    return result;
                                }
                                if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_MAIN_MENU) {
                                    MACRO_CALL_MEMBER(UI::MenuTextInputState_Func::activateModalDialogAndClearText,
                                        (&DAT_MenuTextInputState))(UI::Enums::MMT_MAIN_MENU_OPTIONS);
                                    result = 0;
                                    ;
                                    return result;
                                }
                            }
                        // the shared `return 0`; a return at each jump instead: 95.6% -> 95.3%
                        handledReturn:
                            result = 0;
                            ;
                            return result;
                        }
                    }
                }
            }
            MACRO_CALL_MEMBER(UI::MenuModalComposition_Func::activateModalDialog, (&DAT_MenuModalComposition1))(
                UI::Enums::MMT_NONE, FALSE);
        // the crusade choice shares this switch to the main menu, as in the original
        toMainMenu:
            MACRO_CALL_MEMBER(Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(UI::Enums::MVT_MAIN_MENU, 0);
            result = 0;
            ;
            return result;
        case 'P':
            /*
              P
             */
            inGameMenu = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))();
            if ((((inGameMenu) && (DAT_MenuModalComposition1.activeModalDialogID == UI::Enums::MMT_NONE))
                    && (DAT_GameCore.gameMode_2 != Game::GM_EDITOR))
                && ((DAT_GameCore.gameMode_2 != Game::GM_SIEGE_THAT
                    && (DAT_GameSynchronyState.currentGameMode != Game::GM_MULTIPLAYER)))) {
                DAT_GameCore.gamePausedLogical ^= 1;
                if (DAT_GameCore.gamePausedLogical) {
                    MACRO_CALL(UI::DisplayElements_Func::CheckDisplayElementByIDAndSetForUnlimitedDisplay)(
                        UI::Enums::DEID_GAME_PAUSED_TEXT, 1);
                    DAT_TileMapState.currentMapperCommand = Map::M_MAPPER_NULL;
                    if (DAT_GameCore.genieVoiceActive) {
                        /*
                          "Game paused"
                         */
                        MACRO_CALL_MEMBER(Audio::SFX::SFXState_Func::playWAVSFX, (&DAT_SFXState))("game_paused.wav");
                    }
                } else {
                    if (DAT_GameCore.genieVoiceActive) {
                        /*
                          "Game running"
                         */
                        MACRO_CALL_MEMBER(Audio::SFX::SFXState_Func::playWAVSFX, (&DAT_SFXState))("game_running.wav");
                    }
                }
            }
            break;
        case 'H':
            /*
              H
             */
            if ((((lParam & 0x40000000U))
                    || (inGameMenu = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))(),
                        !inGameMenu))
                || (DAT_MenuModalComposition1.activeModalDialogID != UI::Enums::MMT_NONE))
                break;
            if (DAT_ModifierKeyState.shift) {
                if (DAT_GameCore.viewportFocusBeforeKeepHotkey != -1) {
                    MACRO_CALL_MEMBER(Rendering::ViewportRenderState_Func::focusOnTile, (&DAT_ViewportRenderState))(
                        DAT_GameCore.viewportFocusBeforeKeepHotkey);
                    if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_BUILDING_AND_STATUS_MENU) {
                        MACRO_CALL_MEMBER(Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                            UI::Enums::MVT_BUILD_MENU, 0);
                    }
                    DAT_GameCore.viewportFocusBeforeKeepHotkey = -1;
                }
            } else if (DAT_ModifierKeyState.ctrl) {
                int const buildingID
                    = DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                          .buildingEntryInfos[OpenSHC::Game::Player::Enums::BEIE_KEEP]
                          .id;
                if (buildingID) {
                    MACRO_CALL_MEMBER(UI::Drawing::AlphaAndButtonSurface_Func::openBuildingStatusMenuForBuildingID,
                        (&AlphaAndButtonSurfaceObj))(buildingID);
                }
            } else {
                _buildingID
                    = DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                          .buildingEntryInfos[OpenSHC::Game::Player::Enums::BEIE_KEEP]
                          .id;
                if (_buildingID) {
                    DAT_GameCore.viewportFocusBeforeKeepHotkey
                        = MACRO_CALL(OpenSHC::Global_Func::ViewportBasedTileNumber)();
                    _buildingY = DAT_BuildingsState.buildings[_buildingID].y;
                    _buildingX = DAT_BuildingsState.buildings[_buildingID].x;
                    MACRO_CALL_MEMBER(Rendering::ViewportRenderState_Func::focusOnCoordinate,
                        (&DAT_ViewportRenderState))((short)_buildingX + 2, (int)((short)_buildingY + 2));
                    MACRO_CALL_MEMBER(UI::Drawing::AlphaAndButtonSurface_Func::openBuildingStatusMenuForBuildingID,
                        (&AlphaAndButtonSurfaceObj))(_buildingID);
                }
            }
            break;
        case 'M':
            /*
              M
             */
            if ((((lParam & 0x40000000U))
                    || (inGameMenu = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))(),
                        !inGameMenu))
                || (DAT_MenuModalComposition1.activeModalDialogID != UI::Enums::MMT_NONE))
                break;
            if (DAT_ModifierKeyState.shift) {
                if (DAT_GameCore.viewportFocusBeforeMarketHotkey != -1) {
                    MACRO_CALL_MEMBER(Rendering::ViewportRenderState_Func::focusOnTile, (&DAT_ViewportRenderState))(
                        DAT_GameCore.viewportFocusBeforeMarketHotkey);
                    if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_BUILDING_AND_STATUS_MENU) {
                        MACRO_CALL_MEMBER(Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                            UI::Enums::MVT_BUILD_MENU, 0);
                    }
                    DAT_GameCore.viewportFocusBeforeMarketHotkey = -1;
                }
            } else if (DAT_ModifierKeyState.ctrl) {
                int const buildingID
                    = DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                          .buildingEntryInfos[OpenSHC::Game::Player::Enums::BEIE_MARKETPLACE]
                          .id;
                if (buildingID) {
                    MACRO_CALL_MEMBER(UI::Drawing::AlphaAndButtonSurface_Func::openBuildingStatusMenuForBuildingID,
                        (&AlphaAndButtonSurfaceObj))(buildingID);
                }
            } else {
                _buildingID
                    = DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                          .buildingEntryInfos[OpenSHC::Game::Player::Enums::BEIE_MARKETPLACE]
                          .id;
                if (_buildingID) {
                    DAT_GameCore.viewportFocusBeforeMarketHotkey
                        = MACRO_CALL(OpenSHC::Global_Func::ViewportBasedTileNumber)();
                    _buildingY = DAT_BuildingsState.buildings[_buildingID].y;
                    _buildingX = DAT_BuildingsState.buildings[_buildingID].x;
                    MACRO_CALL_MEMBER(Rendering::ViewportRenderState_Func::focusOnCoordinate,
                        (&DAT_ViewportRenderState))((short)_buildingX + 2, (int)((short)_buildingY + 2));
                    MACRO_CALL_MEMBER(UI::Drawing::AlphaAndButtonSurface_Func::openBuildingStatusMenuForBuildingID,
                        (&AlphaAndButtonSurfaceObj))(_buildingID);
                }
            }
            break;
        case 'S':
            /*
              S
             */
            if (((!(lParam & 0x40000000U))
                    && (inGameMenu = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))(),
                        inGameMenu))
                && (DAT_MenuModalComposition1.activeModalDialogID == UI::Enums::MMT_NONE)) {
                signpostID = DAT_GameState.mapAndTime.signpostIDs[DAT_00df5538];
                if (signpostID) {
                    MACRO_CALL_MEMBER(Rendering::ViewportRenderState_Func::focusOnCoordinate,
                        (&DAT_ViewportRenderState))((short)DAT_BuildingsState.buildings[signpostID].x + 1,
                        (int)((short)DAT_BuildingsState.buildings[signpostID].y + 1));
                }
                DAT_00df5538++;
                if ((int)DAT_00df5538 >= 8) {
                    DAT_00df5538 = 0;
                }
                tries = 1;
                signpostID = DAT_GameState.mapAndTime.signpostIDs[DAT_00df5538];
                while (!signpostID) {
                    DAT_00df5538++;
                    if ((int)DAT_00df5538 >= 8) {
                        DAT_00df5538 = 0;
                    }
                    tries++;
                    if (tries >= 8)
                        break;
                    signpostID = DAT_GameState.mapAndTime.signpostIDs[DAT_00df5538];
                }
            }
            break;
        case 'B':
            /*
              B
             */
            if ((((lParam & 0x40000000U))
                    || (inGameMenu = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))(),
                        !inGameMenu))
                || (DAT_MenuModalComposition1.activeModalDialogID != UI::Enums::MMT_NONE))
                break;
            if (DAT_ModifierKeyState.shift) {
                if (DAT_GameCore.viewportFocusBeforeBarracksHotkey != -1) {
                    MACRO_CALL_MEMBER(Rendering::ViewportRenderState_Func::focusOnTile, (&DAT_ViewportRenderState))(
                        DAT_GameCore.viewportFocusBeforeBarracksHotkey);
                    if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_BUILDING_AND_STATUS_MENU) {
                        MACRO_CALL_MEMBER(Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                            UI::Enums::MVT_BUILD_MENU, 0);
                    }
                    DAT_GameCore.viewportFocusBeforeBarracksHotkey = -1;
                }
            } else if (DAT_ModifierKeyState.ctrl) {
                _barracksCtrl
                    = DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                          .buildingEntryInfos[OpenSHC::Game::Player::Enums::BEIE_BARRACKS]
                          .id;
                if (_barracksCtrl) {
                    MACRO_CALL_MEMBER(UI::Drawing::AlphaAndButtonSurface_Func::openBuildingStatusMenuForBuildingID,
                        (&AlphaAndButtonSurfaceObj))(_barracksCtrl);
                }
            } else {
                _buildingID
                    = DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                          .buildingEntryInfos[OpenSHC::Game::Player::Enums::BEIE_BARRACKS]
                          .id;
                if (_buildingID) {
                    DAT_GameCore.viewportFocusBeforeBarracksHotkey
                        = MACRO_CALL(OpenSHC::Global_Func::ViewportBasedTileNumber)();
                    _buildingY = DAT_BuildingsState.buildings[_buildingID].y;
                    _buildingX = DAT_BuildingsState.buildings[_buildingID].x;
                    MACRO_CALL_MEMBER(Rendering::ViewportRenderState_Func::focusOnCoordinate,
                        (&DAT_ViewportRenderState))((short)_buildingX + 2, (int)((short)_buildingY + 2));
                    MACRO_CALL_MEMBER(UI::Drawing::AlphaAndButtonSurface_Func::openBuildingStatusMenuForBuildingID,
                        (&AlphaAndButtonSurfaceObj))(_buildingID);
                }
            }
            break;
        case 'I':
            /*
              I
             */
            if ((((lParam & 0x40000000U))
                    || (inGameMenu = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))(),
                        !inGameMenu))
                || (DAT_MenuModalComposition1.activeModalDialogID != UI::Enums::MMT_NONE))
                break;
            if (DAT_ModifierKeyState.shift) {
                if (DAT_GameCore.viewportFocusBeforeEngineersGuildHotkey != -1) {
                    MACRO_CALL_MEMBER(Rendering::ViewportRenderState_Func::focusOnTile, (&DAT_ViewportRenderState))(
                        DAT_GameCore.viewportFocusBeforeEngineersGuildHotkey);
                    if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_BUILDING_AND_STATUS_MENU) {
                        MACRO_CALL_MEMBER(Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                            UI::Enums::MVT_BUILD_MENU, 0);
                    }
                    DAT_GameCore.viewportFocusBeforeEngineersGuildHotkey = -1;
                }
            } else if (DAT_ModifierKeyState.ctrl) {
                int const buildingID
                    = DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                          .buildingEntryInfos[OpenSHC::Game::Player::Enums::BEIE_ENGINEERSGUILD]
                          .id;
                if (buildingID) {
                    MACRO_CALL_MEMBER(UI::Drawing::AlphaAndButtonSurface_Func::openBuildingStatusMenuForBuildingID,
                        (&AlphaAndButtonSurfaceObj))(buildingID);
                }
            } else {
                _buildingID
                    = DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                          .buildingEntryInfos[OpenSHC::Game::Player::Enums::BEIE_ENGINEERSGUILD]
                          .id;
                if (_buildingID) {
                    DAT_GameCore.viewportFocusBeforeEngineersGuildHotkey
                        = MACRO_CALL(OpenSHC::Global_Func::ViewportBasedTileNumber)();
                    _buildingY = DAT_BuildingsState.buildings[_buildingID].y;
                    _buildingX = DAT_BuildingsState.buildings[_buildingID].x;
                    MACRO_CALL_MEMBER(Rendering::ViewportRenderState_Func::focusOnCoordinate,
                        (&DAT_ViewportRenderState))((short)_buildingX + 2, (int)((short)_buildingY + 2));
                    MACRO_CALL_MEMBER(UI::Drawing::AlphaAndButtonSurface_Func::openBuildingStatusMenuForBuildingID,
                        (&AlphaAndButtonSurfaceObj))(_buildingID);
                }
            }
            break;
        case 'L':
            /*
              L
             */
            if (((!(lParam & 0x40000000U))
                    && (inGameMenu = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))(),
                        inGameMenu))
                && (DAT_MenuModalComposition1.activeModalDialogID == UI::Enums::MMT_NONE)) {
                if (!DAT_ModifierKeyState.shift) {
                    lordUnitID
                        = DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                              .lordID;
                    if (((lordUnitID) && (DAT_UnitsState.units[lordUnitID].unitType == Map::Units::UT_LORD))
                        && ((DAT_UnitsState.units[lordUnitID].owner
                                == DAT_GameSynchronyState.currentPlayerSlotID
                            && (DAT_UnitsState.units[lordUnitID].logicalState == Map::Units::ULS_NORMAL)))) {
                        MACRO_CALL_MEMBER(Rendering::ViewportRenderState_Func::focusOnTile,
                            (&DAT_ViewportRenderState))(DAT_UnitsState.units[lordUnitID].tile);
                    }
                } else {
                    for (attempt = 0; attempt < 8; attempt++) {
                        lordID = DAT_ShortcutDefinedData.CyclingLordID;
                        DAT_ShortcutDefinedData.CyclingLordID++;
                        if (DAT_ShortcutDefinedData.CyclingLordID == 9) {
                            DAT_ShortcutDefinedData.CyclingLordID = 1;
                        }
                        lordID = MACRO_CALL_MEMBER(
                            Map::Units::UnitsState_Func::getAliveLordForPlayer, (&DAT_UnitsState))(lordID);
                        if (lordID) {
                            MACRO_CALL_MEMBER(Rendering::ViewportRenderState_Func::focusOnTile,
                                (&DAT_ViewportRenderState))(DAT_UnitsState.units[lordID].tile);
                            break;
                        }
                    }
                }
            }
            break;
        case 'T':
            /*
              T
             */
            if ((((lParam & 0x40000000U))
                    || (inGameMenu = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))(),
                        !inGameMenu))
                || (DAT_MenuModalComposition1.activeModalDialogID != UI::Enums::MMT_NONE))
                break;
            if (DAT_ModifierKeyState.shift) {
                if (DAT_GameCore.field_0x2364 != -1) {
                    MACRO_CALL_MEMBER(Rendering::ViewportRenderState_Func::focusOnTile, (&DAT_ViewportRenderState))(
                        DAT_GameCore.field_0x2364);
                    if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_BUILDING_AND_STATUS_MENU) {
                        MACRO_CALL_MEMBER(Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                            UI::Enums::MVT_BUILD_MENU, 0);
                    }
                    DAT_GameCore.field_0x2364 = -1;
                }
            } else if (DAT_ModifierKeyState.ctrl) {
                int const buildingID
                    = DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                          .buildingEntryInfos[OpenSHC::Game::Player::Enums::BEIE_TUNNELERSGUILD]
                          .id;
                if (buildingID) {
                    MACRO_CALL_MEMBER(UI::Drawing::AlphaAndButtonSurface_Func::openBuildingStatusMenuForBuildingID,
                        (&AlphaAndButtonSurfaceObj))(buildingID);
                }
            } else {
                _buildingID
                    = DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                          .buildingEntryInfos[OpenSHC::Game::Player::Enums::BEIE_TUNNELERSGUILD]
                          .id;
                if (_buildingID) {
                    DAT_GameCore.field_0x2364 = MACRO_CALL(OpenSHC::Global_Func::ViewportBasedTileNumber)();
                    _buildingY = DAT_BuildingsState.buildings[_buildingID].y;
                    _buildingX = DAT_BuildingsState.buildings[_buildingID].x;
                    MACRO_CALL_MEMBER(Rendering::ViewportRenderState_Func::focusOnCoordinate,
                        (&DAT_ViewportRenderState))((short)_buildingX + 2, (int)((short)_buildingY + 2));
                    MACRO_CALL_MEMBER(UI::Drawing::AlphaAndButtonSurface_Func::openBuildingStatusMenuForBuildingID,
                        (&AlphaAndButtonSurfaceObj))(_buildingID);
                }
            }
            break;
        case 'N':
            /*
              N
             */
            if ((((lParam & 0x40000000U))
                    || (inGameMenu = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))(),
                        !inGameMenu))
                || (DAT_MenuModalComposition1.activeModalDialogID != UI::Enums::MMT_NONE))
                break;
            if (DAT_ModifierKeyState.shift) {
                if (DAT_GameCore.viewportFocusBeforeMercenaryHotkey != -1) {
                    MACRO_CALL_MEMBER(Rendering::ViewportRenderState_Func::focusOnTile, (&DAT_ViewportRenderState))(
                        DAT_GameCore.viewportFocusBeforeMercenaryHotkey);
                    if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_BUILDING_AND_STATUS_MENU) {
                        MACRO_CALL_MEMBER(Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                            UI::Enums::MVT_BUILD_MENU, 0);
                    }
                    DAT_GameCore.viewportFocusBeforeMercenaryHotkey = -1;
                }
            } else if (DAT_ModifierKeyState.ctrl) {
                int const buildingID
                    = DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                          .buildingEntryInfos[OpenSHC::Game::Player::Enums::BEIE_MERCENARYPOST]
                          .id;
                if (buildingID) {
                    MACRO_CALL_MEMBER(UI::Drawing::AlphaAndButtonSurface_Func::openBuildingStatusMenuForBuildingID,
                        (&AlphaAndButtonSurfaceObj))(buildingID);
                }
            } else {
                _buildingID
                    = DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                          .buildingEntryInfos[OpenSHC::Game::Player::Enums::BEIE_MERCENARYPOST]
                          .id;
                if (_buildingID) {
                    DAT_GameCore.viewportFocusBeforeMercenaryHotkey
                        = MACRO_CALL(OpenSHC::Global_Func::ViewportBasedTileNumber)();
                    _buildingY = DAT_BuildingsState.buildings[_buildingID].y;
                    _buildingX = DAT_BuildingsState.buildings[_buildingID].x;
                    MACRO_CALL_MEMBER(Rendering::ViewportRenderState_Func::focusOnCoordinate,
                        (&DAT_ViewportRenderState))((short)_buildingX + 2, (int)((short)_buildingY + 2));
                    MACRO_CALL_MEMBER(UI::Drawing::AlphaAndButtonSurface_Func::openBuildingStatusMenuForBuildingID,
                        (&AlphaAndButtonSurfaceObj))(_buildingID);
                }
            }
            break;
        case 'G':
            /*
              G
             */
            if ((((lParam & 0x40000000U))
                    || (inGameMenu = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))(),
                        !inGameMenu))
                || (DAT_MenuModalComposition1.activeModalDialogID != UI::Enums::MMT_NONE))
                break;
            if (DAT_ModifierKeyState.shift) {
                if (DAT_GameCore.viewportFocusBeforeGranaryHotkey != -1) {
                    MACRO_CALL_MEMBER(Rendering::ViewportRenderState_Func::focusOnTile, (&DAT_ViewportRenderState))(
                        DAT_GameCore.viewportFocusBeforeGranaryHotkey);
                    if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_BUILDING_AND_STATUS_MENU) {
                        MACRO_CALL_MEMBER(Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                            UI::Enums::MVT_BUILD_MENU, 0);
                    }
                    DAT_GameCore.viewportFocusBeforeGranaryHotkey = -1;
                }
            } else if (DAT_ModifierKeyState.ctrl) {
                int const buildingID
                    = DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                          .buildingEntryInfos[OpenSHC::Game::Player::Enums::BEIE_GRANARY]
                          .id;
                if (buildingID) {
                    MACRO_CALL_MEMBER(UI::Drawing::AlphaAndButtonSurface_Func::openBuildingStatusMenuForBuildingID,
                        (&AlphaAndButtonSurfaceObj))(buildingID);
                }
            } else {
                _buildingID
                    = DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                          .buildingEntryInfos[OpenSHC::Game::Player::Enums::BEIE_GRANARY]
                          .id;
                if (_buildingID) {
                    DAT_GameCore.viewportFocusBeforeGranaryHotkey
                        = MACRO_CALL(OpenSHC::Global_Func::ViewportBasedTileNumber)();
                    _buildingY = DAT_BuildingsState.buildings[_buildingID].y;
                    _buildingX = DAT_BuildingsState.buildings[_buildingID].x;
                    MACRO_CALL_MEMBER(Rendering::ViewportRenderState_Func::focusOnCoordinate,
                        (&DAT_ViewportRenderState))((short)_buildingX + 2, (int)((short)_buildingY + 2));
                    MACRO_CALL_MEMBER(UI::Drawing::AlphaAndButtonSurface_Func::openBuildingStatusMenuForBuildingID,
                        (&AlphaAndButtonSurfaceObj))(_buildingID);
                }
            }
            break;
        case 'A':
            /*
              A
             */
            if ((((lParam & 0x40000000U))
                    || (_akeyIngameMenuCheck
                        = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))(),
                        !_akeyIngameMenuCheck))
                || (DAT_MenuModalComposition1.activeModalDialogID != UI::Enums::MMT_NONE))
                break;
            if (DAT_ModifierKeyState.shift) {
                if (DAT_GameCore.viewportFocusBeforeArmoryHotkey != -1) {
                    MACRO_CALL_MEMBER(Rendering::ViewportRenderState_Func::focusOnTile, (&DAT_ViewportRenderState))(
                        DAT_GameCore.viewportFocusBeforeArmoryHotkey);
                    if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_BUILDING_AND_STATUS_MENU) {
                        MACRO_CALL_MEMBER(Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                            UI::Enums::MVT_BUILD_MENU, 0);
                    }
                    DAT_GameCore.viewportFocusBeforeArmoryHotkey = -1;
                }
            } else if (DAT_ModifierKeyState.ctrl) {
                _armoryCtrl
                    = DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                          .buildingEntryInfos[OpenSHC::Game::Player::Enums::BEIE_ARMORY]
                          .id;
                if (_armoryCtrl) {
                    MACRO_CALL_MEMBER(UI::Drawing::AlphaAndButtonSurface_Func::openBuildingStatusMenuForBuildingID,
                        (&AlphaAndButtonSurfaceObj))(_armoryCtrl);
                }
            } else {
                _buildingID
                    = DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                          .buildingEntryInfos[OpenSHC::Game::Player::Enums::BEIE_ARMORY]
                          .id;
                if (_buildingID) {
                    DAT_GameCore.viewportFocusBeforeArmoryHotkey
                        = MACRO_CALL(OpenSHC::Global_Func::ViewportBasedTileNumber)();
                    _buildingY = DAT_BuildingsState.buildings[_buildingID].y;
                    _buildingX = DAT_BuildingsState.buildings[_buildingID].x;
                    MACRO_CALL_MEMBER(Rendering::ViewportRenderState_Func::focusOnCoordinate,
                        (&DAT_ViewportRenderState))((short)_buildingX + 2, (int)((short)_buildingY + 2));
                    MACRO_CALL_MEMBER(UI::Drawing::AlphaAndButtonSurface_Func::openBuildingStatusMenuForBuildingID,
                        (&AlphaAndButtonSurfaceObj))(_buildingID);
                }
            }
            break;
        case 'X':
            /*
              X
             */
            inGameMenu = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))();
            if (((inGameMenu) && (DAT_MenuModalComposition1.activeModalDialogID == UI::Enums::MMT_NONE))
                && (!DAT_MouseState.rightClickState)) {
                rotation = (DAT_TileMapState.mapOrientation + 2) % 8;
                MACRO_CALL_MEMBER(Map::TileMapState_Func::setMapRotation, (&DAT_TileMapState))(rotation);
            }
            break;
        case 'C':
            /*
              C
             */
            inGameMenu = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))();
            if (((inGameMenu) && (DAT_MenuModalComposition1.activeModalDialogID == UI::Enums::MMT_NONE))
                && (!DAT_MouseState.rightClickState)) {
                rotation = (DAT_TileMapState.mapOrientation + 6) % 8;
                MACRO_CALL_MEMBER(Map::TileMapState_Func::setMapRotation, (&DAT_TileMapState))(rotation);
            }
            break;
        case 'V':
            /*
              V
             */
            inGameMenu = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))();
            if (((inGameMenu) && (DAT_MenuModalComposition1.activeModalDialogID == UI::Enums::MMT_NONE))
                && (!DAT_MouseState.rightClickState)) {
                MACRO_CALL_MEMBER(Map::TileMapState_Func::triggerLoweredView, (&DAT_TileMapState))(3);
                DAT_ModifierKeyState.v = 1;
            }
            break;
        case 'Z':
            /*
              Z
             */
            if (((((lParam & 0x40000000U))
                     || (inGameMenu
                         = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))(),
                         !inGameMenu))
                    || (DAT_MenuModalComposition1.activeModalDialogID != UI::Enums::MMT_NONE))
                || (DAT_MouseState.rightClickState))
                break;
            if (DAT_ViewportRenderState.viewportState.isZoomedOutUnk) {
                MACRO_CALL_MEMBER(Rendering::ViewportRenderState_Func::resetupViewport, (&DAT_ViewportRenderState))(
                    0);
            } else {
                MACRO_CALL_MEMBER(Rendering::ViewportRenderState_Func::resetupViewport, (&DAT_ViewportRenderState))(
                    1);
            }
            DAT_WindowAndDirectDraw.unk_resetViewportRelated = 2;
            DAT_UIDragDropDefinedData.MenuView_TriggerInitial = TRUE;
            break;
        case 'Q':
            /*
              Q
             */
            if (((DAT_MenuModalComposition1.activeModalDialogID == UI::Enums::MMT_NONE)
                    && (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_BUILD_MENU))
                && ((DAT_GameCore.activeMenuTab.tabType == UI::Enums::BASMTT_SIEGETENT_BATTERINGRAM
                    || (DAT_GameCore.activeMenuTab.tabType == UI::Enums::BASMTT_SIEGETENT_SHIELD)))) {
                MACRO_CALL_MEMBER(Map::Units::TribesState_Func::queueUnitStance, (&DAT_TribesState))(
                    DAT_TribesState.DAT_CurrentTribeID, 0);
            }
            break;
        case 'W':
            /*
              W
             */
            if (((DAT_MenuModalComposition1.activeModalDialogID == UI::Enums::MMT_NONE)
                    && (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_BUILD_MENU))
                && ((DAT_GameCore.activeMenuTab.tabType == UI::Enums::BASMTT_SIEGETENT_BATTERINGRAM
                    || (DAT_GameCore.activeMenuTab.tabType == UI::Enums::BASMTT_SIEGETENT_SHIELD)))) {
                MACRO_CALL_MEMBER(Map::Units::TribesState_Func::queueUnitStance, (&DAT_TribesState))(
                    DAT_TribesState.DAT_CurrentTribeID, 1);
            }
            break;
        case 'E':
            /*
              E
             */
            if (((DAT_MenuModalComposition1.activeModalDialogID == UI::Enums::MMT_NONE)
                    && (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_BUILD_MENU))
                && ((DAT_GameCore.activeMenuTab.tabType == UI::Enums::BASMTT_SIEGETENT_BATTERINGRAM
                    || (DAT_GameCore.activeMenuTab.tabType == UI::Enums::BASMTT_SIEGETENT_SHIELD)))) {
                MACRO_CALL_MEMBER(Map::Units::TribesState_Func::queueUnitStance, (&DAT_TribesState))(
                    DAT_TribesState.DAT_CurrentTribeID, 2);
            }
            break;
        case VK_NUMPAD0:
        case VK_NUMPAD1:
        case VK_NUMPAD2:
        case VK_NUMPAD3:
        case VK_NUMPAD4:
        case VK_NUMPAD5:
        case VK_NUMPAD6:
        case VK_NUMPAD7:
        case VK_NUMPAD8:
        case VK_NUMPAD9:
            /*
              numpad numbers
             */
            wParam -= '0';
        case '0':
        case '1':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
        case '7':
        case '8':
        case '9':
            /*
              0-9
             */
            if (!(lParam & 0x40000000U)
                && DAT_MenuModalComposition1.activeModalDialogID == UI::Enums::MMT_NONE
                && MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))()) {
                if (DAT_ModifierKeyState.ctrl) {
                    if (DAT_ModifierKeyState.alt) {
                        goto numberKeys;
                    }
                    _currentSelectionID = DAT_TribesState.DAT_CurrentTribeID;
                    if (((_currentSelectionID) && (DAT_TileMapState.shiftRelated0or3 == 1))
                        && (DAT_TribesState.DAT_CurrentTribeID)) {
                        MACRO_CALL_MEMBER(Game::GameStateStructures_Func::clearTribeHotKey, (&DAT_GameState))(
                            wParam - '0');
                        MACRO_CALL_MEMBER(Game::GameStateStructures_Func::assignSelectionToKey, (&DAT_GameState))(
                            wParam - '0', _currentSelectionID);
                    }
                } else {
                    if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_BUILDING_AND_STATUS_MENU) {
                        if (DAT_GameCore.activeMenuTab.tabType
                            == UI::Enums::BASMTT_BARRACKS_OR_MPMENU_MODEM) {
                            int assemblyPoint;
                            switch (wParam) {
                            case '1':
                                assemblyPoint = 0;
                                break;
                            case '2':
                                assemblyPoint = 2;
                                break;
                            case '3':
                                assemblyPoint = 3;
                                break;
                            case '4':
                                assemblyPoint = 1;
                                break;
                            case '5':
                                assemblyPoint = 4;
                                break;
                            case '6':
                                assemblyPoint = 5;
                                break;
                            case '7':
                                assemblyPoint = 6;
                                break;
                            default:
                                goto defaultProc;
                            }
                            MACRO_CALL(UI::MenuItems::General_Func::MenuItemActionHandler_General_ToolbarButtonPressed)(
                                (Map::MappersEnum)(Map::M_MAPPER_PLACE_ASSEMBLY_POINT1 + assemblyPoint));
                            break;
                        }
                        if (DAT_GameCore.activeMenuTab.tabType == UI::Enums::BASMTT_MERCENARYPOST) {
                            int assemblyPoint;
                            switch (wParam) {
                            case '1':
                                assemblyPoint = 0;
                                break;
                            case '2':
                                assemblyPoint = 2;
                                break;
                            case '3':
                                assemblyPoint = 4;
                                break;
                            case '4':
                                assemblyPoint = 3;
                                break;
                            case '5':
                                assemblyPoint = 1;
                                break;
                            case '6':
                                assemblyPoint = 6;
                                break;
                            case '7':
                                assemblyPoint = 5;
                                break;
                            default:
                                goto defaultProc;
                            }
                            MACRO_CALL(UI::MenuItems::General_Func::MenuItemActionHandler_General_ToolbarButtonPressed)(
                                (Map::MappersEnum)(Map::M_MAPPER_PLACE_ASSEMBLY_POINTM1 + assemblyPoint));
                            break;
                        }
                        if (DAT_GameCore.activeMenuTab.tabType == UI::Enums::BASMTT_ENGINEERSGUILD) {
                            uint const engineersPoint = wParam - '1';
                            if (engineersPoint <= 1) {
                                MACRO_CALL(
                                    UI::MenuItems::General_Func::MenuItemActionHandler_General_ToolbarButtonPressed)(
                                    (Map::MappersEnum)(Map::M_MAPPER_PLACE_ASSEMBLY_POINTE1 + engineersPoint));
                            }
                            break;
                        }
                        if (DAT_GameCore.activeMenuTab.tabType == UI::Enums::BASMTT_TUNNELERSGUILD) {
                            if (wParam - '1' == 0) {
                                MACRO_CALL(
                                    UI::MenuItems::General_Func::MenuItemActionHandler_General_ToolbarButtonPressed)(
                                    Map::M_MAPPER_PLACE_ASSEMBLY_POINTT1);
                            }
                            break;
                        }
                        if (DAT_GameCore.activeMenuTab.tabType == UI::Enums::BASMTT_CATHEDRAL) {
                            if (wParam - '1' == 0) {
                                MACRO_CALL(
                                    UI::MenuItems::General_Func::MenuItemActionHandler_General_ToolbarButtonPressed)(
                                    Map::M_MAPPER_PLACE_ASSEMBLY_POINTK1);
                            }
                            break;
                        }
                    }
                    shortcutKey = wParam - '0';
                    shortcutTaken = MACRO_CALL_MEMBER(
                        Map::Units::UnitsState_Func::isUnitShortcutAvailable, (&DAT_UnitsState))(shortcutKey);
                    if (!shortcutTaken) {
                        MACRO_CALL_MEMBER(Map::Units::UnitsState_Func::queueEscapeCommand, (&DAT_UnitsState))();
                        MACRO_CALL_MEMBER(Map::Units::UnitsState_Func::makeSelectionBasedOnShortcut,
                            (&DAT_UnitsState))(shortcutKey);
                        if (0 < DAT_UnitsState.totalUnitsInSelection) {
                            if (DAT_GameCore.buildmenuMenuTabToSwitchTo.tabType
                                != UI::Enums::BASMTT_SIEGETENT_BATTERINGRAM) {
                                DAT_GameCore.tabTypeSiegeSubset
                                    = DAT_GameCore.buildmenuMenuTabToSwitchTo.buildMenuTab;
                            }
                            DAT_GameCore.buildmenuMenuTabToSwitchTo.tabType
                                = UI::Enums::BASMTT_SIEGETENT_BATTERINGRAM;
                            MACRO_CALL_MEMBER(Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                                UI::Enums::MVT_BUILD_MENU, 0);
                            DAT_TileMapState.shiftRelated0or3 = 1;
                            DAT_UnitsState.pendingUnitControlMode = TRUE;
                            DAT_UnitsState.unitControlsRelated = 1;
                            DAT_UnitsState.hasEngineerSelected = FALSE;
                            DAT_UIDragDropDefinedData.MenuView_TriggerInitial = TRUE;
                        }
                    } else {
                        int unitID;
                        int i = 0;
                        while ((unitID = DAT_GameState.hotkeyTribes[shortcutKey].units[i].id) == -1) {
                            i++;
                            if (i >= 2500) {
                                break;
                            }
                        }
                        if (0 < unitID) {
                            MACRO_CALL_MEMBER(Rendering::ViewportRenderState_Func::focusOnCoordinate,
                                (&DAT_ViewportRenderState))((int)DAT_UnitsState.units[unitID].x,
                                (int)(DAT_UnitsState.units[unitID].y));
                        }
                    }
                }
            }
            break;
        case VK_ADD:
            if ((lParam & 0x40000000U)
                || !MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))()
                || DAT_MenuModalComposition1.activeModalDialogID != UI::Enums::MMT_NONE
                || (DAT_GameSynchronyState.currentGameMode != Game::GM_SOLITARY
                    && DAT_GameSynchronyState.currentGameMode != Game::GM_SKIRMISH_SINGLE_PLAYER)
                || DAT_GameCore.gameSpeedLevel >= 90) {
                break;
            }
            DAT_GameCore.gameSpeedLevel += 5;
            if (DAT_GameCore.gameSpeedLevel > 90) {
                DAT_GameCore.gameSpeedLevel = 90;
            }
            MACRO_CALL(UI::DisplayElements_Func::ActivateGameSpeedAndResourceLackDisplayElementUnk)(
                UI::Enums::DEID_GAME_SPEED_TEXT, 1, 5000);
            break;
        case VK_SUBTRACT:
            if ((lParam & 0x40000000U)
                || !MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))()
                || DAT_MenuModalComposition1.activeModalDialogID != UI::Enums::MMT_NONE
                || (DAT_GameSynchronyState.currentGameMode != Game::GM_SOLITARY
                    && DAT_GameSynchronyState.currentGameMode != Game::GM_SKIRMISH_SINGLE_PLAYER)
                || DAT_GameCore.gameSpeedLevel <= 10) {
                break;
            }
            DAT_GameCore.gameSpeedLevel -= 5;
            if (DAT_GameCore.gameSpeedLevel < 20) {
                DAT_GameCore.gameSpeedLevel = 20;
            }
            MACRO_CALL(UI::DisplayElements_Func::ActivateGameSpeedAndResourceLackDisplayElementUnk)(
                UI::Enums::DEID_GAME_SPEED_TEXT, 1, 5000);
            break;
        case VK_F3:
        case VK_F4:
        case VK_F5:
        case VK_F6:
        case VK_F7:
        case VK_F8:
        case VK_F9:
        case VK_F10:
            goto functionKeys;
        }
        break;
    case WM_SYSKEYDOWN:
        /*
          WM_SYSKEYDOWN (ALT + ?)
         */
        DAT_ModifierKeyState.keyDownUnk = 1;
        switch (wParam) {
        case VK_RETURN:
            goto defaultProc;
        case VK_MENU:
            result = 1;
            /*
              VK_MENU (ALT key)
             */
            ;
            return result;
        case 'H':
            /*
              H
             */
            if (DAT_GameCore.gameMode_2 == Game::GM_EDITOR) {
                DAT_GameCore.isTimeHalted = (BOOLEnum)(!DAT_GameCore.isTimeHalted2);
                DAT_GameCore.isTimeHalted2 = DAT_GameCore.isTimeHalted;
            }
            break;
        case 'Q':
            /*
              Q
             */
            _screenshotInGameMenuCheck
                = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))();
            if (_screenshotInGameMenuCheck) {
                MACRO_CALL_MEMBER(UI::Drawing::WindowAndDirectDraw_Func::takeScreenshot, (&DAT_WindowAndDirectDraw))(
                    DAT_ShortcutDefinedData.ScreenshotFilenameVariant);
                DAT_ShortcutDefinedData.ScreenshotFilenameVariant++;
            }
            break;
        case 'D':
            /*
              key: D
             */
            if ((DAT_GameCore.currentMenuViewType == UI::Enums::MVT_MAP_EDITOR_LANDSCAPING)
                || ((DAT_GameCore.currentMenuViewType == UI::Enums::MVT_BUILD_MENU
                    && (DAT_GameCore.gameMode_2 == Game::GM_EDITOR)))) {
                DAT_ViewportRenderState.DAT_MapEditorDisplayLayer++;
                if (2 < (int)DAT_ViewportRenderState.DAT_MapEditorDisplayLayer) {
                    DAT_ViewportRenderState.DAT_MapEditorDisplayLayer = 0;
                }
                MACRO_CALL(UI::DisplayElements_Func::CheckDisplayElementByIDAndSetForUnlimitedDisplay)(
                    UI::Enums::DEID_CONNECT_AND_PATH_LINKAGE_INFO_TEXT,
                    (dword)((int)(DAT_ViewportRenderState.DAT_MapEditorDisplayLayer)));
            }
            break;
        case 'T':
            if ((DAT_GameSynchronyState.currentGameMode != Game::GM_SOLITARY)
                && (DAT_GameSynchronyState.currentGameMode != Game::GM_SKIRMISH_SINGLE_PLAYER)) {
                MACRO_CALL(UI::DisplayElements_Func::TogglePlayerPingDisplayElementUnk)(
                    UI::Enums::DEID_PLAYER_PING_Unk_19, 1);
            }
            break;
        case 'E':
            /*
              key E
             */
            if (((DAT_GameCore.currentMenuViewType == UI::Enums::MVT_MAP_EDITOR_PROPERTIES)
                    || (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_MAP_EDITOR_LANDSCAPING))
                || ((DAT_GameCore.currentMenuViewType == UI::Enums::MVT_BUILD_MENU
                    && (DAT_GameCore.gameMode_2 == Game::GM_EDITOR)))) {
                MACRO_CALL_MEMBER(Map::Units::UnitsState_Func::killAllUnownedUnits, (&DAT_UnitsState))();
            }
            break;
        case 'K':
            /*
              K
             */
            if ((DAT_GameSynchronyState.currentGameMode == Game::GM_SOLITARY)
                && (DAT_GameCore.cheatModeFlag)) {
                DAT_GameCore.solitaryAllBuildingsAreFree
                    = (BOOLEnum)(!DAT_GameCore.solitaryAllBuildingsAreFree);
            }
            break;
        case 'U':
            /*
              U
             */
            if (((DAT_GameSynchronyState.currentGameMode == Game::GM_SOLITARY)
                    && (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_BUILDING_AND_STATUS_MENU))
                && (DAT_BuildingsState.buildings[DAT_BuildingsState.menuSelectedBuildingID]
                        .buildingType
                    == Map::Buildings::BT_DUNGEON)) {
                DAT_GameCore.solitaryAltUDungeon = TRUE;
            }
            break;
        case 'C':
            /*
              c was pressed
             */
            if ((DAT_GameCore.cheatModeFlag)
                && (_cheatInGameMenuCheck1
                    = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))(),
                    _cheatInGameMenuCheck1 == 0)) {
                DAT_GameCore.unlockAllHistoricalCampaigns = 1;
            }
            break;
        case 'X':
            /*
              X
             */
            if ((DAT_GameSynchronyState.currentGameMode != Game::GM_MULTIPLAYER)
                && (DAT_GameCore.cheatModeFlag)) {
                DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID].popularity
                    = 10000;
                _pGold = DAT_GameState.playerDataArray[_currentPlayerSlotID].currentResources + 15;
                *_pGold += 1000;
            }
            break;
        case 'R':
            /*
              R
             */
            DAT_GameCore.altRToggleMinimapHideWildlife
                = DAT_GameCore.altRToggleMinimapHideWildlife == 0;
            break;
        case 'V':
            /*
              V
             */
            if (DAT_GameCore.gameMode_2 == Game::GM_EDITOR) {
                _lordID = DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                              .lordID;
                if (_lordID) {
                    _playerLordUID
                        = DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID]
                              .lordUID;
                    _lordUID = DAT_UnitsState.units[_lordID].uid;
                    DAT_GameState.playerDataArray[DAT_GameSynchronyState.currentPlayerSlotID].lordID
                        = 0;
                    DAT_GameState.playerDataArray[_currentPlayerSlotID].lordUID = 0;
                    if (_playerLordUID == _lordUID) {
                        DAT_UnitsState.units[_lordID].logicalState = Map::Units::ULS_REMOVE;
                    }
                }
                DAT_GameState.playerDataArray[_currentPlayerSlotID].lordKilledByPlayerID = 0;
            }
            break;
        case VK_OEM_COMMA:
            /*
              COMMA
             */
            if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_MAP_EDITOR_PROPERTIES) {
                if (DAT_MenuModalComposition1.activeModalDialogID
                    == UI::Enums::MMT_EDITOR_MAP_TYPE_QUICK_CHANGE) {
                    MACRO_CALL_MEMBER(UI::MenuModalComposition_Func::activateModalDialog,
                        (&DAT_MenuModalComposition1))(UI::Enums::MMT_NONE, FALSE);
                } else if (DAT_MenuModalComposition1.activeModalDialogID == UI::Enums::MMT_NONE) {
                    MACRO_CALL_MEMBER(UI::MenuModalComposition_Func::activateModalDialog,
                        (&DAT_MenuModalComposition1))(UI::Enums::MMT_EDITOR_MAP_TYPE_QUICK_CHANGE, FALSE);
                }
            }
            break;
        case VK_OEM_3:
        case VK_OEM_7:
            /*
              ~ or single quote `
             */
            if (DAT_GameCore.currentMenuViewType == UI::Enums::MVT_EDIT_SCENARIO) {
                DAT_GameState.mapAndTime.editScenarioExtraOptions ^= 1;
            }
            break;
        case VK_NUMPAD0:
        case VK_NUMPAD1:
        case VK_NUMPAD2:
        case VK_NUMPAD3:
        case VK_NUMPAD4:
        case VK_NUMPAD5:
        case VK_NUMPAD6:
        case VK_NUMPAD7:
        case VK_NUMPAD8:
        case VK_NUMPAD9:
            wParam -= '0';
        case '0':
        case '1':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
        case '7':
        case '8':
        case '9':
            /*
              0 - 9
             */
            /*
              ? basically, pressing a number above the letters on keyboard or on the numpad
             */
            if (!MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))()) {
                break;
            }
        // ctrl+alt+number shares the plain number-key handling, as in the original
        numberKeys:
            /*
              basically we pressed a number on the keypad or above the letters
             */
            if (DAT_ModifierKeyState.ctrl) {
                _screenOffset = 8;
                if (DAT_TileMapState.mapOrientation) {
                    if (DAT_TileMapState.mapOrientation == 6) {
                        _screenOffset = 80408;
                    } else if (DAT_TileMapState.mapOrientation == 4) {
                        _screenOffset = 160808;
                    } else if (DAT_TileMapState.mapOrientation == 2) {
                        _screenOffset = 241208;
                    }
                }
                DAT_GameState.playerDataArray[8].specialBuildingAssemblyPoints[wParam - 6]
                    = *(XYPairShort*)(DAT_ViewportRenderState.screenPointToTileNumber
                        + (DAT_ViewportRenderState.viewportState.viewportX / 32)
                        + (DAT_ViewportRenderState.viewportState.viewportY / 16
                              + DAT_ViewportRenderState.viewportState.mbr_0xb0 / 2)
                            * 401
                        + DAT_ViewportRenderState.viewportState.mbr_0xac + _screenOffset);
            } else {
                _tile = DAT_GameState.playerDataArray[8].specialBuildingAssemblyPoints[wParam - 6];
                if (*(int*)&_tile >= 0) {
                    MACRO_CALL_MEMBER(Rendering::ViewportRenderState_Func::focusOnTile, (&DAT_ViewportRenderState))(
                        *(int*)&_tile);
                }
            }
            break;
        case VK_F10:
        // the F1 to F10 handling; the key cases above end here, as in the original
        functionKeys:
            /*
              F1-F10 without F2
             */
            if ((DAT_GameCore.gameMode_2 == Game::GM_SKIRMISH_AND_MULTIPLAYER)
                && (_tauntInGameMenuCheck
                    = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))(),
                    _tauntInGameMenuCheck != 0)) {
                DAT_GameSynchronyState.DAT_ChatMessageReceiverArray[1] = 1;
                DAT_GameSynchronyState.DAT_ChatMessageReceiverArray[2] = 1;
                DAT_GameSynchronyState.DAT_ChatMessageReceiverArray[3] = 1;
                DAT_GameSynchronyState.DAT_ChatMessageReceiverArray[4] = 1;
                DAT_GameSynchronyState.DAT_ChatMessageReceiverArray[5] = 1;
                DAT_GameSynchronyState.DAT_ChatMessageReceiverArray[6] = 1;
                DAT_GameSynchronyState.DAT_ChatMessageReceiverArray[7] = 1;
                DAT_GameSynchronyState.DAT_ChatMessageReceiverArray[8] = 1;
                if (DAT_ModifierKeyState.ctrl) {
                    wParam += (VK_BACK | VK_RBUTTON);
                }
                DAT_GameSynchronyState.DAT_ChatTauntOrMessage = wParam - VK_DIVIDE;
                MACRO_CALL_MEMBER(Synchrony::GameSynchronyState_Func::queueCommand, (&DAT_GameSynchronyState))(
                    Synchrony::GCT_TAUNT_OR_CHAT);
                if ((DAT_GameSynchronyState.currentGameMode == Game::GM_SKIRMISH_SINGLE_PLAYER)
                    && (DAT_GameSynchronyState.DAT_ChatTauntOrMessage != 6)) {
                    MACRO_CALL_MEMBER(AI::AICState_Func::setTriggerForAITauntResponse, (&DAT_AICState))();
                }
            } else if (((wParam <= VK_F1)
                           && (((DAT_GameCore.gameMode_2 == Game::GM_BUILDERUnk
                                    && (DAT_MapPropertiesState.SEC_U3_MapType2_1 == Map::MT_JUST_BUILD))
                               && (_fkeyIngameMenuCheck
                                   = MACRO_CALL_MEMBER(Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))(),
                                   _fkeyIngameMenuCheck))))
                && (!DAT_ModifierKeyState.shift)) {
                MACRO_CALL_MEMBER(Map::MapPropertiesState_Func::openEventTriggerMenu, (&DAT_MapPropertiesState))(
                    wParam - VK_F1);
                break;
            }
        case VK_F11:
        case VK_F12:
            /*
              F11 or F12
             */
            wParam = VK_SPACE;
        }
        break;
    case WM_CHAR:
        /*
         **** Note that keydown events are translated in char events if not swalloed   ****      WM_CHAR
         */
        MACRO_CALL_MEMBER(Text::UserTextHandler_Func::handleCharacterCode, (&DAT_UserTextHandlerState))(wParam);
        MACRO_CALL_MEMBER(Text::UserTextHandler_Func::handleCharacterIntoInputBuffer, (&DAT_UserTextHandlerState))(
            wParam);
        break;
    case WM_KEYUP:
        /*
          WM_KEYUP
         */
        switch (wParam) {
        case VK_RIGHT:
            /*
              VK_RIGHT
             */
            DAT_ScrollingHandler.rightKeyDown_0x18 = FALSE;
            break;
        case VK_LEFT:
            /*
              VK_LEFT
             */
            DAT_ScrollingHandler.leftKeyDown_0x1c = FALSE;
            break;
        case VK_UP:
            /*
              VK_UP
             */
            DAT_ScrollingHandler.upKeyDown_0x24 = FALSE;
            break;
        case VK_DOWN:
            /*
              VK_DOWN
             */
            DAT_ModifierKeyState.downArrow = 0;
            DAT_ScrollingHandler.downKeyDown_0x20 = FALSE;
        }
        break;
        break;
    case WM_MOUSEMOVE:
        MACRO_CALL_MEMBER(Input::MouseState_Func::updateMousePositionAndClicks, (&DAT_MouseState))(
            (short)lParam, (short)((uint)lParam >> 0x10), Input::Mouse::MCI_MOVE);
        break;
    case WM_RBUTTONUP:
        _clickType = Input::Mouse::MCI_RIGHTUP;
        MACRO_CALL_MEMBER(Input::MouseState_Func::updateMousePositionAndClicks, (&DAT_MouseState))(
            (short)lParam, (short)((uint)lParam >> 0x10), _clickType);
        break;
    case WM_RBUTTONDOWN:
        MACRO_CALL_MEMBER(Input::MouseState_Func::updateMousePositionAndClicks, (&DAT_MouseState))(
            (short)lParam, (short)((uint)lParam >> 0x10), Input::Mouse::MCI_RIGHTDOWN);
        break;
    case WM_LBUTTONUP:
        _clickType = Input::Mouse::MCI_LEFTUP;
        MACRO_CALL_MEMBER(Input::MouseState_Func::updateMousePositionAndClicks, (&DAT_MouseState))(
            (short)lParam, (short)((uint)lParam >> 0x10), _clickType);
        break;
    case WM_LBUTTONDOWN:
        MACRO_CALL_MEMBER(Input::MouseState_Func::updateMousePositionAndClicks, (&DAT_MouseState))(
            (short)lParam, (short)((uint)lParam >> 0x10), Input::Mouse::MCI_LEFTDOWN);
        break;
    case WM_MBUTTONUP:
        _clickType = Input::Mouse::MCI_MIDUP;
        MACRO_CALL_MEMBER(Input::MouseState_Func::updateMousePositionAndClicks, (&DAT_MouseState))(
            (short)lParam, (short)((uint)lParam >> 0x10), _clickType);
        break;
    case WM_MBUTTONDOWN:
        MACRO_CALL_MEMBER(Input::MouseState_Func::updateMousePositionAndClicks, (&DAT_MouseState))(
            (short)lParam, (short)((uint)lParam >> 0x10), Input::Mouse::MCI_MIDDOWN);
        break;
    case WM_MOUSEWHEEL:
        MACRO_CALL_MEMBER(Input::MouseState_Func::updateMouseWheelStatus, (&DAT_MouseState))(
            (int)(short)(wParam >> 0x10));
    }
// unhandled keys and messages share the DefWindowProcA call, as in the original
defaultProc:
    result = DefWindowProcA(windowHandle, message, wParam, lParam);
    ;
    return result;
}

}
