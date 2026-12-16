#include "../Global.func.hpp"

#include "OpenSHC/AI/AICState.func.hpp"
#include "OpenSHC/AI/AIVState.func.hpp"
#include "OpenSHC/Audio/MSS/SoundSystem.func.hpp"
#include "OpenSHC/Audio/SFX/SFXState.func.hpp"
#include "OpenSHC/Game/GameCore.func.hpp"
#include "OpenSHC/Game/GameStateStructures.func.hpp"
#include "OpenSHC/Game/Skirmish.func.hpp"
#include "OpenSHC/IO.func.hpp"
#include "OpenSHC/IO/BitMapState.func.hpp"
#include "OpenSHC/IO/ResourceManager.func.hpp"
#include "OpenSHC/IO/SettingsFileState.func.hpp"
#include "OpenSHC/Input/ModifierKeyState.func.hpp"
#include "OpenSHC/Input/MouseState.func.hpp"
#include "OpenSHC/Map/Buildings/BuildingsState.func.hpp"
#include "OpenSHC/Map/Navigation/PathFindingState.func.hpp"
#include "OpenSHC/Map/TileMapState.func.hpp"
#include "OpenSHC/OS.func.hpp"
#include "OpenSHC/Rendering/Bink/BinkControlClass.func.hpp"
#include "OpenSHC/Rendering/ViewportRenderState.func.hpp"
#include "OpenSHC/Synchrony/GameSynchronyState.func.hpp"
#include "OpenSHC/Text/TextManager.func.hpp"
#include "OpenSHC/UI/DisplayElements.func.hpp"
#include "OpenSHC/UI/Drawing.func.hpp"
#include "OpenSHC/UI/Drawing/PencilRenderCore.func.hpp"
#include "OpenSHC/UI/Drawing/TextureRenderCore.func.hpp"
#include "OpenSHC/UI/Drawing/WindowAndDirectDraw.func.hpp"
#include "OpenSHC/UI/Helpers.func.hpp"
#include "OpenSHC/UI/HoveredState.func.hpp"
#include "OpenSHC/UI/Menu.func.hpp"
#include "OpenSHC/UI/MenuHandlerState.func.hpp"
#include "OpenSHC/UI/MenuModalComposition.func.hpp"
#include "OpenSHC/UI/MinimapViewState.func.hpp"
#include "OpenSHC/UI/ScrollingHandler.func.hpp"
#include "OpenSHC/Util/Timing/Stopwatch.func.hpp"
#include "OpenSHC/DE/SHCDE/eMusicIDs.hpp"
#include "OpenSHC/Game/GameMode.hpp"
#include "OpenSHC/Game/GameMode2.hpp"
#include "OpenSHC/Map/MapConstants.hpp"
#include "OpenSHC/Rendering/ScreenResolutionEnum.hpp"
#include "OpenSHC/UI/Enums/BuildingsAndStatusMenuTabType.hpp"
#include "OpenSHC/UI/Enums/MenuItemHandleState.hpp"
#include "OpenSHC/UI/Enums/MenuViewType.hpp"
#include "OpenSHC/UI/Menu.hpp"
#include "OpenSHC/WindowsHelper/Enums/BOOLEnum.hpp"
#include "OpenSHC/string-literals.hpp"

#include "OpenSHC/Globals/COL_BLACK.hpp"
#include "OpenSHC/Globals/DAT_AICState.hpp"
#include "OpenSHC/Globals/DAT_AIVState.hpp"
#include "OpenSHC/Globals/DAT_BinkControlState.hpp"
#include "OpenSHC/Globals/DAT_BitMapState.hpp"
#include "OpenSHC/Globals/DAT_BuildingsState.hpp"
#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameLoopStopwatch.hpp"
#include "OpenSHC/Globals/DAT_GameState.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_HoveredState.hpp"
#include "OpenSHC/Globals/DAT_MapDefinedData.hpp"
#include "OpenSHC/Globals/DAT_MenuHandlerState.hpp"
#include "OpenSHC/Globals/DAT_MenuModalComposition1.hpp"
#include "OpenSHC/Globals/DAT_MenuModalComposition2.hpp"
#include "OpenSHC/Globals/DAT_MenuModalComposition3.hpp"
#include "OpenSHC/Globals/DAT_MinimapViewState.hpp"
#include "OpenSHC/Globals/DAT_ModifierKeyState.hpp"
#include "OpenSHC/Globals/DAT_MouseState.hpp"
#include "OpenSHC/Globals/DAT_PathFindingState.hpp"
#include "OpenSHC/Globals/DAT_PencilRenderCore.hpp"
#include "OpenSHC/Globals/DAT_RenderMiniMapOrBinkFlag.hpp"
#include "OpenSHC/Globals/DAT_RenderingDefinedData.hpp"
#include "OpenSHC/Globals/DAT_ResourceManager.hpp"
#include "OpenSHC/Globals/DAT_SFXState.hpp"
#include "OpenSHC/Globals/DAT_ScrollingHandler.hpp"
#include "OpenSHC/Globals/DAT_SettingsFileState.hpp"
#include "OpenSHC/Globals/DAT_SoundSystemState.hpp"
#include "OpenSHC/Globals/DAT_TextManagerObject.hpp"
#include "OpenSHC/Globals/DAT_TextureRenderCoreObject.hpp"
#include "OpenSHC/Globals/DAT_TileMapState.hpp"
#include "OpenSHC/Globals/DAT_UIDragDropDefinedData.hpp"
#include "OpenSHC/Globals/DAT_ViewportRenderState.hpp"
#include "OpenSHC/Globals/DAT_WindowAndDirectDraw.hpp"
#include "OpenSHC/Globals/FLAG_JokeAIMessageArray.hpp"
#include "OpenSHC/Globals/TIME_2.hpp"
#include "OpenSHC/Globals/TIME_ReceivedMessage_1.hpp"
#include "OpenSHC/Globals/TIME_ReceivedMessage_2.hpp"
#include "OpenSHC/Globals/TIME_Sum_1.hpp"

namespace OpenSHC {

using OpenSHC::DE::SHCDE::eMusicIDs;
using OpenSHC::Game::GameMode;
using OpenSHC::Game::GameMode2;
using OpenSHC::Rendering::ScreenResolutionEnum;
using OpenSHC::UI::Menu;
using OpenSHC::UI::Enums::BuildingsAndStatusMenuTabType;
using OpenSHC::UI::Enums::MenuItemHandleState;
using OpenSHC::UI::Enums::MenuViewType;
using OpenSHC::WindowsHelper::Enums::BOOLEnum;

inline static void renderCurrentMenu(Menu* menu)
{
    MACRO_CALL_MEMBER(OpenSHC::UI::Menu_Func::handleMenuItems, menu)(OpenSHC::UI::Enums::MIHS_PREPARE_AND_RENDER);
    MACRO_CALL_MEMBER(OpenSHC::UI::Menu_Func::renderConstructionMenu, menu)();
}

// FUNCTION: STRONGHOLDCRUSADER 0x0057BE10
int __stdcall Global::WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd)
{
    CHAR executablePath[260];

    GetModuleFileNameA(NULL, executablePath, 260);
    // Cut the executable name off, leaving the directory
    for (int separatorIndex = (int)(strlen(executablePath) - 1); separatorIndex >= 0; separatorIndex--) {
        if (executablePath[separatorIndex] == '\\') {
            executablePath[separatorIndex] = '\0';
            break;
        }
    }
    MACRO_CALL_MEMBER(OpenSHC::IO::ResourceManager_Func::loadConfigPathTxt, (&DAT_ResourceManager))();
    if (DAT_TextureRenderCoreObject.bufferAllocStateUnk_0x0) {
        return -1;
    }

    void* singleInstanceMutex = CreateMutexA(NULL, 0, s_Global_FireflyStrongholdCrusader_005abf6c);
    // Only go here if Crusader is already running
    if (singleInstanceMutex && (GetLastError() == 183)) {
        CloseHandle(singleInstanceMutex);
        MessageBoxA(NULL, s_Stronghold_Crusader_is_already_r_005abf28, s_Stronghold_Crusader_Error_005abf50, 0);
        return -1;
    }

    MACRO_CALL_MEMBER(OpenSHC::Text::TextManager_Func::loadCRTex, (&DAT_TextManagerObject))();
    DAT_GameCore.directDrawStatus = MACRO_CALL(OpenSHC::Global_Func::DetectDXVersionByLoadingDDRAW)();
    UINT timerResolution;
    BOOL timerResolutionSet = 0;
    TIMECAPS timerCaps;
    if (!timeGetDevCaps(&timerCaps, 8)) {
        timerResolutionSet = 1;
        timerResolution = min(max(timerCaps.wPeriodMin, 1), timerCaps.wPeriodMax);
        timeBeginPeriod(timerResolution);
    }
    MACRO_CALL_MEMBER(OpenSHC::IO::SettingsFileState_Func::readUserConfig, (&DAT_SettingsFileState))();
    MACRO_CALL(OpenSHC::Game::Skirmish_Func::ReadSkMasters2)();
    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::WindowAndDirectDraw_Func::createCrusaderWindow,
        (&DAT_WindowAndDirectDraw))(hInstance, s_Crusader_005a22b8, 101);
    DAT_MouseState.waitCursorToggle = 1;
    MACRO_CALL(OpenSHC::UI::Helpers_Func::SetCursorDependingOnProgramState)();
    MACRO_CALL_MEMBER(
        OpenSHC::UI::Drawing::WindowAndDirectDraw_Func::prepareWindowAndDDraw_2Unk, (&DAT_WindowAndDirectDraw))(
        TRUE, (ScreenResolutionEnum)DAT_WindowAndDirectDraw.currentGameResolution);
    MACRO_CALL_MEMBER(OpenSHC::Audio::MSS::SoundSystem_Func::initMiles, (&DAT_SoundSystemState))();
    MACRO_CALL_MEMBER(OpenSHC::IO::BitMapState_Func::loadFacesBMP, (&DAT_BitMapState))();
    MACRO_CALL_MEMBER(OpenSHC::AI::AIVState_Func::setAvailableAIV, (&DAT_AIVState))();
    MACRO_CALL_MEMBER(OpenSHC::Input::MouseState_Func::loadAndSetCursor, (&DAT_MouseState))(
        104, 105, 114, 0, 0, 0, 0, 0);
    DAT_GameCore.canBeginMainLoop = 0;
    MACRO_CALL_MEMBER(OpenSHC::UI::MenuHandlerState_Func::initializeUI, (&DAT_MenuHandlerState))(
        DAT_RenderingDefinedData.MenuViewIDMenuMapping,
        (OpenSHC::UI::UC*)DAT_RenderingDefinedData.UCArray, (char*)s_stronghold_uc_005ab8e4);
    MACRO_CALL_MEMBER(OpenSHC::UI::MenuHandlerState_Func::setupBuildMenuState, (&DAT_MenuHandlerState))(17, 516);
    /*
      setup the load menu
     */

    MACRO_CALL_MEMBER(OpenSHC::UI::MenuHandlerState_Func::setupMenuForRendering, (&DAT_MenuHandlerState))(
        OpenSHC::UI::Enums::MVT_INTRO_LOGOS);
    DAT_TextureRenderCoreObject.totalLoadedGfx = 0;
    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::loadGfxFile, (&DAT_TextureRenderCoreObject))(
        s_frontend_loading_tgx_005abf10);
    /*
      processExtremeTrailCsv
     */

    // The original passes the AICState as this to the empty function
    ((void(__fastcall*)(OpenSHC::AI::AICState*))MACRO_CALL(OpenSHC::Global_Func::DoNothing))((&DAT_AICState));
    int mainMenuBorderHeight = DAT_WindowAndDirectDraw.mainMenuBorderHeight;
    int mainMenuBorderWidth = DAT_WindowAndDirectDraw.mainMenuBorderWidth;
    Menu* loadingMenu = DAT_MenuHandlerState.currentMenu;
    loadingMenu->yPosition = mainMenuBorderHeight;
    loadingMenu->xPosition = mainMenuBorderWidth;
    DAT_MenuHandlerState.y = mainMenuBorderHeight;
    DAT_MenuHandlerState.x = mainMenuBorderWidth;
    MACRO_CALL_MEMBER(
        OpenSHC::UI::Drawing::TextureRenderCore_Func::drawGfxOnFlaggedSurface, (&DAT_TextureRenderCoreObject))(0,
        (DAT_WindowAndDirectDraw.resolutionX - DAT_TextureRenderCoreObject.loadedGfxArray[0].width)
            / 2,
        (DAT_WindowAndDirectDraw.resolutionY - DAT_TextureRenderCoreObject.loadedGfxArray[0].height)
            / 2);
    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawBlendedBlackBox, (&DAT_PencilRenderCore))(
        DAT_MenuHandlerState.x + 231, DAT_MenuHandlerState.y + 566,
        DAT_MenuHandlerState.x + 569, DAT_MenuHandlerState.y + 584, 20);
    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::PencilRenderCore_Func::drawBorderBox, (&DAT_PencilRenderCore))(
        DAT_MenuHandlerState.x + 231, DAT_MenuHandlerState.y + 566,
        DAT_MenuHandlerState.x + 569, DAT_MenuHandlerState.y + 584, COL_BLACK.shortValue);
    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::WindowAndDirectDraw_Func::renderBltAndFlip, (&DAT_WindowAndDirectDraw))(
        0);
    MACRO_CALL_MEMBER(OpenSHC::Audio::MSS::SoundSystem_Func::setupVolumeAndSoundID, (&DAT_SoundSystemState))(
        OpenSHC::DE::SHCDE::MUSIC_TUNE_CHOIR2);
    MACRO_CALL_MEMBER(OpenSHC::Audio::MSS::SoundSystem_Func::playRandomAmbientMusic, (&DAT_SoundSystemState))();
    MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::TextureRenderCore_Func::loadGmFiles, (&DAT_TextureRenderCoreObject))(
        DAT_MapDefinedData.GMNameArray[0]);
    MACRO_CALL_MEMBER(OpenSHC::Text::TextManager_Func::setupFontSizeClassObjects, (&DAT_TextManagerObject))();
    DAT_GameCore.missionNumber1to20 = 1000;
    MACRO_CALL_MEMBER(OpenSHC::Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
        OpenSHC::UI::Enums::MVT_INTRO_LOGOS, 0);
    MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::handleCommandLineArguments,
        (&DAT_GameSynchronyState))(lpCmdLine);
    MACRO_CALL_MEMBER(OpenSHC::Audio::SFX::SFXState_Func::loadSFX, (&DAT_SFXState))(0);
    MACRO_CALL_MEMBER(OpenSHC::IO::ResourceManager_Func::loadMapHeaders, (&DAT_ResourceManager))(TRUE);
    if (!DAT_GameSynchronyState.useTCPIP) {
        MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::setupAllMapSections, (&DAT_TileMapState))();
    }
    DAT_TileMapState.mapSize = OpenSHC::Map::MC_MAP_XY_LIMIT;
    MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::resetHeightAndMapBorders, (&DAT_TileMapState))(400);
    DAT_PathFindingState.toggleUpdateSeparateAreaTileMap = 1;
    MACRO_CALL_MEMBER(OpenSHC::Map::Navigation::PathFindingState_Func::updatePathLinkageLayerForEachBuildingAtEachTile,
        (&DAT_PathFindingState))();
    MACRO_CALL_MEMBER(
        OpenSHC::Map::Navigation::PathFindingState_Func::updateSeparateAreaTileMap, (&DAT_PathFindingState))(1);
    MACRO_CALL_MEMBER(
        OpenSHC::Map::Buildings::BuildingsState_Func::updatePathLinkageLayerForAllBuildings, (&DAT_BuildingsState))();
    MACRO_CALL_MEMBER(OpenSHC::Map::TileMapState_Func::forceFullTileMapRedraw, (&DAT_TileMapState))();
    MACRO_CALL_MEMBER(OpenSHC::UI::MinimapViewState_Func::setTileColorsDependingOnMapSize, (&DAT_MinimapViewState))(
        0, 100);
    MACRO_CALL_MEMBER(OpenSHC::UI::MinimapViewState_Func::setMapPropertyDependingOnMapSize, (&DAT_MinimapViewState))(
        0, 100);
    MACRO_CALL_MEMBER(
        OpenSHC::Rendering::ViewportRenderState_Func::setViewportBasedOnMapSize, (&DAT_ViewportRenderState))();
    TIME_Sum_1 = timeGetTime();
    TIME_2 = TIME_Sum_1;
    for (int messageIndex = 0; messageIndex < 17; messageIndex++) {
        FLAG_JokeAIMessageArray[messageIndex] = FALSE;
    }
    MACRO_CALL_MEMBER(OpenSHC::Map::Buildings::BuildingsState_Func::initBuildingCosts, (&DAT_BuildingsState))();
    DAT_GameCore.canBeginMainLoop = 1;
    DAT_MouseState.waitCursorToggle = 0;
    if (!DAT_WindowAndDirectDraw.postWindowCloseMessage) {
        for (;;) {
            /*
              game loop start
             */
            tagMSG windowMessage;
            if (PeekMessageA(&windowMessage, NULL, 0, 0, 0)) {
                if (!GetMessageA(&windowMessage, NULL, 0, 0))
                    break; // Break the game loop
                TranslateMessage(&windowMessage);
                DispatchMessageA(&windowMessage);
            } else {
                if ((!DAT_WindowAndDirectDraw.isNotProcessingInputEvents
                        && DAT_WindowAndDirectDraw.gameFocused)
                    || (DAT_GameSynchronyState.currentGameMode != OpenSHC::Game::GM_SOLITARY
                        && (DAT_GameSynchronyState.currentGameMode
                            != OpenSHC::Game::GM_SKIRMISH_SINGLE_PLAYER))) {
                    MACRO_CALL(OpenSHC::Global_Func::PlayJokeVideoBasedOnCurrentTimeAndPlayTime)();
                    MACRO_CALL_MEMBER(OpenSHC::AI::AICState_Func::someChatMessageSelection, (&DAT_AICState))();
                    MACRO_CALL_MEMBER(OpenSHC::Util::Timing::Stopwatch_Func::start, (&DAT_GameLoopStopwatch))();
                    MACRO_CALL_MEMBER(OpenSHC::Input::ModifierKeyState_Func::updateCtrlShiftAltKeyStateMemory,
                        (&DAT_ModifierKeyState))();
                    MACRO_CALL_MEMBER(OpenSHC::Game::GameCore_Func::processMenuViewSwitch, (&DAT_GameCore))();
                    MACRO_CALL_MEMBER(
                        OpenSHC::Audio::MSS::SoundSystem_Func::playRandomAmbientMusic, (&DAT_SoundSystemState))();
                    /*
                      receive commands when in multiplayer
                     */

                    MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::receiveAllTransmittedCommands,
                        (&DAT_GameSynchronyState))();
                    if (!DAT_WindowAndDirectDraw.isNotProcessingInputEvents
                        && DAT_WindowAndDirectDraw.gameFocused) {
                        MACRO_CALL_MEMBER(OpenSHC::Input::MouseState_Func::updateMouseStateBasedOnCursorAndTime,
                            (&DAT_MouseState))();
                        MACRO_CALL(OpenSHC::UI::Helpers_Func::SetCursorDependingOnProgramState)();
                    }
                    DAT_GameCore.gameTicksLastLoop = DAT_GameCore.gameTicksThisLoop;
                    DAT_GameCore.gameTicksThisLoop
                        = MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::determineGameTicksToPerform,
                            (&DAT_GameSynchronyState))(DAT_GameSynchronyState.currentPlayerSlotID);
                    MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::queueSynchronizedAutosaveProtocol,
                        (&DAT_GameSynchronyState))();
                    MACRO_CALL_MEMBER(OpenSHC::Game::GameCore_Func::viewportAndScrollingRelated, (&DAT_GameCore))();
                    if (DAT_GameCore.gameTicksThisLoop) {
                        DAT_GameCore.timeBeforeRunningGameTicksThisLoop = timeGetTime();
                    }
                    for (DAT_GameCore.performedGameTicksThisLoop = 0;
                        (int)DAT_GameCore.performedGameTicksThisLoop
                        < (int)DAT_GameCore.gameTicksThisLoop;
                        DAT_GameCore.performedGameTicksThisLoop++) {
                        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::processWaitingCommands,
                            (&DAT_GameSynchronyState))();
                        /*
                          game ticks are done here
                         */

                        MACRO_CALL_MEMBER(
                            OpenSHC::Game::GameStateStructures_Func::processGameTick, (&DAT_GameState))();
                        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::receiveAllTransmittedCommands,
                            (&DAT_GameSynchronyState))();
                        MACRO_CALL_MEMBER(OpenSHC::Rendering::Bink::BinkControlClass_Func::processBinkFrames,
                            (&DAT_BinkControlState))();
                        MACRO_CALL(OpenSHC::UI::Helpers_Func::TacticalPowersFill)();
                        if (DAT_GameSynchronyState.DAT_GameHalted) {
                            break;
                        }
                    }
                    if (DAT_GameCore.gameTicksThisLoop) {
                        DAT_GameCore.averageTimePerGameTick
                            = (timeGetTime() - DAT_GameCore.timeBeforeRunningGameTicksThisLoop)
                            / DAT_GameCore.gameTicksThisLoop;
                    }
                    if (MACRO_CALL_MEMBER(OpenSHC::Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))()) {
                        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::checkMultiplayerLaggingPlayers,
                            (&DAT_GameSynchronyState))();
                    }
                    if (!DAT_WindowAndDirectDraw.isNotProcessingInputEvents
                        && DAT_WindowAndDirectDraw.gameFocused) {
                        MACRO_CALL_MEMBER(
                            OpenSHC::UI::ScrollingHandler_Func::handleScrolling, (&DAT_ScrollingHandler))();
                        MACRO_CALL_MEMBER(
                            OpenSHC::UI::MenuModalComposition_Func::update, (&DAT_MenuModalComposition2))();
                        if (!DAT_MenuModalComposition2.minus1
                            && (MACRO_CALL_MEMBER(
                                    OpenSHC::UI::MenuModalComposition_Func::update, (&DAT_MenuModalComposition3))(),
                                !DAT_MenuModalComposition3.minus1)) {
                            MACRO_CALL_MEMBER(
                                OpenSHC::UI::MenuModalComposition_Func::update, (&DAT_MenuModalComposition1))();
                        }
                        if ((((!DAT_MenuModalComposition1.minus1
                                  && !DAT_MenuModalComposition2.minus1)
                                 && !DAT_MenuModalComposition3.minus1)
                                && !DAT_GameCore.hasMenuRenderedUnk)
                            || DAT_BinkControlState.unknown01_zero[1]) {
                            MACRO_CALL_MEMBER(OpenSHC::UI::Menu_Func::updateMenuButtons,
                                DAT_MenuHandlerState.currentMenu)();
                        }
                        MACRO_CALL_MEMBER(
                            OpenSHC::UI::HoveredState_Func::calculateHoveredTile, (&DAT_HoveredState))();
                        if (MACRO_CALL_MEMBER(
                                OpenSHC::Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))()) {
                            if (((DAT_GameCore.activeMenuTab.tabType
                                     != OpenSHC::UI::Enums::BASMTT_SIEGETENT_SIEGETOWER)
                                    && (DAT_GameCore.activeMenuTab.tabType
                                        != OpenSHC::UI::Enums::BASMTT_SIEGETENT_SHIELD))
                                || (DAT_WindowAndDirectDraw.pendingBltMode = 2,
                                    DAT_GameCore.currentMenuViewType
                                        == OpenSHC::UI::Enums::MVT_BUILDING_AND_STATUS_MENU)) {
                                DAT_WindowAndDirectDraw.pendingBltMode = 1;
                            }
                            DAT_GameCore.currentlyInGameUnk_0xa4 = TRUE;
                            MACRO_CALL_MEMBER(OpenSHC::Rendering::ViewportRenderState_Func::renderMap,
                                (&DAT_ViewportRenderState))();
                            MACRO_CALL(OpenSHC::UI::DisplayElements_Func::RenderDisplayElementsUnk)();
                            MACRO_CALL_MEMBER(
                                OpenSHC::Rendering::ViewportRenderState_Func::updateBuildingPreviewPosition,
                                (&DAT_ViewportRenderState))(
                                DAT_MouseState.screenSpaceX, ((DAT_MouseState.screenSpaceY)));
                            MACRO_CALL_MEMBER(
                                OpenSHC::Input::MouseState_Func::drawMouseBasedBox, (&DAT_MouseState))();
                            MACRO_CALL_MEMBER(
                                OpenSHC::Input::MouseState_Func::renderPreviewAtMouseLocation, (&DAT_MouseState))();
                        }
                        MACRO_CALL_MEMBER(OpenSHC::Rendering::Bink::BinkControlClass_Func::processBinkFrames,
                            (&DAT_BinkControlState))();
                        DAT_GameCore.hasMenuRenderedUnk = 0;
                        if (DAT_GameCore.gameMode_2 == OpenSHC::Game::GM_CRUSADER_TUTORIAL
                            || DAT_GameCore.countdown
                            || DAT_UIDragDropDefinedData.MenuView_TriggerInitial
                            || !MACRO_CALL_MEMBER(
                                OpenSHC::Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))()
                            || DAT_MenuHandlerState.isBuildMenuTransitioning_0x18
                            || DAT_GameState.mapAndTime.weekChanged
                            || MACRO_CALL_MEMBER(OpenSHC::Game::GameCore_Func::isInBuildingTab, (&DAT_GameCore))()) {
                            if (MACRO_CALL_MEMBER(
                                    OpenSHC::Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))()) {
                                DAT_WindowAndDirectDraw.unk_resetViewportRelated = 2;
                            }
                            MACRO_CALL_MEMBER(OpenSHC::Rendering::Bink::BinkControlClass_Func::copyBinkToVideoBuffer,
                                (&DAT_BinkControlState))(2);
                            MACRO_CALL(OpenSHC::UI::Drawing_Func::RenderCurrentMenuView)();
                            MACRO_CALL_MEMBER(OpenSHC::Rendering::Bink::BinkControlClass_Func::copyBinkToVideoBuffer,
                                (&DAT_BinkControlState))(1);
                            renderCurrentMenu(DAT_MenuHandlerState.currentMenu);
                        } else if (DAT_GameCore.currentMenuViewType
                            == OpenSHC::UI::Enums::MVT_MAP_EDITOR_LANDSCAPING) {
                            if (DAT_GameCore.activeMenuTab.tabType
                                != OpenSHC::UI::Enums::BASMTT_SIEGETENT_SIEGETOWER) {
                                DAT_MinimapViewState.needsRedraw = 1;
                                MACRO_CALL_MEMBER(OpenSHC::UI::MinimapViewState_Func::renderMinimapLandscaping,
                                    (&DAT_MinimapViewState))(DAT_MenuHandlerState.x + 664,
                                    ((DAT_MenuHandlerState.y + 464)), ((128)), ((128)));
                                DAT_WindowAndDirectDraw.unk_resetViewportRelated = 4;
                            }
                        } else if (((DAT_GameCore.currentMenuViewType == OpenSHC::UI::Enums::MVT_BUILD_MENU)
                                       && (DAT_GameCore.activeMenuTab.tabType
                                           != OpenSHC::UI::Enums::BASMTT_SIEGETENT_SIEGETOWER)
                                       && (DAT_GameCore.activeMenuTab.tabType
                                           != OpenSHC::UI::Enums::BASMTT_SIEGETENT_SHIELD))
                            || DAT_GameCore.currentMenuViewType
                                == OpenSHC::UI::Enums::MVT_BUILDING_AND_STATUS_MENU) {
                            if (!DAT_BinkControlState.binkObjPtrArray[0]
                                && (!DAT_BinkControlState.binkObjPtrArray[1]
                                    && !DAT_GameCore.isBinkVideoPlaying)) {
                                DAT_RenderMiniMapOrBinkFlag ^= TRUE;
                                if (DAT_RenderMiniMapOrBinkFlag) {
                                    DAT_MinimapViewState.needsRedraw = 1;
                                    MACRO_CALL_MEMBER(OpenSHC::UI::MinimapViewState_Func::renderMinimapMain,
                                        (&DAT_MinimapViewState))();
                                    DAT_WindowAndDirectDraw.unk_resetViewportRelated = 3;
                                }
                            } else {
                                MACRO_CALL_MEMBER(
                                    OpenSHC::Rendering::Bink::BinkControlClass_Func::copyBinkToVideoBuffer,
                                    (&DAT_BinkControlState))(1);
                                DAT_WindowAndDirectDraw.unk_resetViewportRelated = 3;
                                DAT_RenderMiniMapOrBinkFlag = FALSE;
                            }
                        }
                        MACRO_CALL_MEMBER(
                            OpenSHC::UI::Menu_Func::handleMenuItems, DAT_MenuHandlerState.currentMenu)(
                            OpenSHC::UI::Enums::MIHS_PREPARE_AND_RENDER_FOR_FLAG_0X800000);
                        /*
                          draw modal dialogs
                         */

                        MACRO_CALL_MEMBER(
                            OpenSHC::UI::MenuModalComposition_Func::renderMenuModal, (&DAT_MenuModalComposition1))();
                        MACRO_CALL_MEMBER(
                            OpenSHC::UI::MenuModalComposition_Func::renderMenuModal, (&DAT_MenuModalComposition3))();
                        MACRO_CALL_MEMBER(
                            OpenSHC::UI::MenuModalComposition_Func::renderMenuModal, (&DAT_MenuModalComposition2))();
                        MACRO_CALL_MEMBER(OpenSHC::Rendering::Bink::BinkControlClass_Func::copyBinkToVideoBuffer,
                            (&DAT_BinkControlState))(0);
                        MACRO_CALL_MEMBER(
                            OpenSHC::UI::Drawing::TextureRenderCore_Func::moveOverlappingMenuPartsToMapSurface,
                            (&DAT_TextureRenderCoreObject))();
                        MACRO_CALL_MEMBER(OpenSHC::Audio::SFX::SFXState_Func::soundRelatedMethod1, (&DAT_SFXState))();
                        MACRO_CALL_MEMBER(OpenSHC::UI::Drawing::WindowAndDirectDraw_Func::renderBltAndFlip,
                            (&DAT_WindowAndDirectDraw))(0);
                    }
                    MACRO_CALL_MEMBER(OpenSHC::Util::Timing::Stopwatch_Func::stop, (&DAT_GameLoopStopwatch))();
                    if (!DAT_GameCore.gamePausedLogical
                        && !MACRO_CALL_MEMBER(OpenSHC::Game::GameCore_Func::isGameHaltingMenuOpen, (&DAT_GameCore))()
                        && MACRO_CALL_MEMBER(
                            OpenSHC::Game::GameCore_Func::getAreWeInAInGameMenu, (&DAT_GameCore))()) {
                        if (TIME_ReceivedMessage_2) {
                            int pausedDuration = timeGetTime() - TIME_ReceivedMessage_2;
                            TIME_ReceivedMessage_2 = 0;
                            DAT_GameCore.timeSum_2 += pausedDuration;
                        }
                    } else if (!TIME_ReceivedMessage_2) {
                        TIME_ReceivedMessage_2 = timeGetTime();
                    }
                    if (TIME_ReceivedMessage_1) {
                        int unfocusedDuration = timeGetTime() - TIME_ReceivedMessage_1;
                        TIME_ReceivedMessage_1 = 0;
                        TIME_Sum_1 += unfocusedDuration;
                    }
                } else {
                    MACRO_CALL_MEMBER(OpenSHC::Audio::SFX::SFXState_Func::soundRelatedMethod1, (&DAT_SFXState))();
                    MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::receiveAllTransmittedCommands,
                        (&DAT_GameSynchronyState))();
                    WaitMessage();
                    if (!TIME_ReceivedMessage_1) {
                        TIME_ReceivedMessage_1 = timeGetTime();
                    }
                    if (!TIME_ReceivedMessage_2) {
                        TIME_ReceivedMessage_2 = timeGetTime();
                    }
                }
            }
            if (DAT_WindowAndDirectDraw.postWindowCloseMessage == 1) {
                PostMessageA(DAT_WindowAndDirectDraw.windowHandle, WM_CLOSE, 0, 0);
                DAT_WindowAndDirectDraw.postWindowCloseMessage = 0;
            }
        }
    }

    /*
      game loop end
     */

    if (timerResolutionSet == 1) {
        timeEndPeriod(timerResolution);
    }
    MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::disconnectDPlay, (&DAT_GameSynchronyState))();
    MACRO_CALL_MEMBER(OpenSHC::IO::SettingsFileState_Func::writeUserConfig, (&DAT_SettingsFileState))();
    MACRO_CALL(OpenSHC::Game::Skirmish_Func::WriteSkMasters2)();
    MACRO_CALL_MEMBER(OpenSHC::Audio::MSS::SoundSystem_Func::shutdownSoundSystem, (&DAT_SoundSystemState))();
    MACRO_CALL_MEMBER(
        OpenSHC::UI::Drawing::WindowAndDirectDraw_Func::finalizeDirectDrawShutdown, (&DAT_WindowAndDirectDraw))();
    if (DAT_GameSynchronyState.openOnClose) {
        ShellExecuteA(NULL, s_open_005abef4, DAT_GameSynchronyState.shellExecuteTarget,
            s__svc_strongholdce_005abefc, NULL, 1);
    }
    // _exit is declared noreturn, so there is no stack cleanup and no epilogue after the call
    MACRO_CALL(OpenSHC::OS_Func::_exit)(0);
    __assume(0);
}

}
