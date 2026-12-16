#include "../FindingNetworkSessions.func.hpp"

#include "OpenSHC/Game/GameCore.func.hpp"
#include "OpenSHC/Input/MouseState.func.hpp"
#include "OpenSHC/OS.func.hpp"
#include "OpenSHC/Synchrony.func.hpp"
#include "OpenSHC/Synchrony/GameSynchronyState.func.hpp"
#include "OpenSHC/UI/MenuItems/LobbyMenu.func.hpp"
#include "OpenSHC/UI/MenuModalComposition.func.hpp"
#include "OpenSHC/DirectPlay/EnumSessionsFlagsEnum.hpp"
#include "OpenSHC/Synchrony/GameCommandType.hpp"
#include "OpenSHC/UI/Enums/MenuModalType.hpp"
#include "OpenSHC/UI/Enums/MenuViewType.hpp"

#include "OpenSHC/Globals/DAT_GameCore.hpp"
#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_MenuModalComposition1.hpp"
#include "OpenSHC/Globals/DAT_MouseState.hpp"
#include "OpenSHC/Globals/DPLAY_CurrentSessionGUID.hpp"
#include "OpenSHC/Globals/GUID_APP.hpp"
#include "OpenSHC/Globals/Menu_LobbyMenu.hpp"

namespace OpenSHC {
namespace UI {
    namespace MenuItems {
        namespace FindingNetworkSessions {

            // FUNCTION: STRONGHOLDCRUSADER 0x00490D90
            void __cdecl MenuItemActionHandler_FindingNetworkSessions_Buttons(
                FindingNetworkSessions_ButtonParameters param_1, ...)
            {
                switch ((int)param_1) {
                case -2:
                    if (DAT_GameSynchronyState.scrollBarItemOffset
                        < DAT_GameSynchronyState.DPLAY_SessionsCount - 10) {
                        DAT_GameSynchronyState.scrollBarItemOffset += 1;
                    }
                    break;
                case -1:
                    if (DAT_GameSynchronyState.scrollBarItemOffset > 0) {
                        DAT_GameSynchronyState.scrollBarItemOffset -= 1;
                    }
                    break;
                case -10000:
                case 3: {
                    DPSESSIONDESC2 description;
                    MACRO_CALL(OpenSHC::OS_Func::_memset)(&description, 0, sizeof(description));
                    description.dwSize = sizeof(description);
                    description.guidApplication = GUID_APP;
                    if (DAT_GameSynchronyState.DPLAYX_4A != NULL) {
                        DAT_GameSynchronyState.DPLAYX_4A->EnumSessions(&description, 0,
                            MACRO_CALL(OpenSHC::Synchrony_Func::EnumSessionsCallback_addSession_async), NULL,
                            OpenSHC::DirectPlay::ESFE_ASYNC_ENUMERATION_STOP);
                    }
                    MACRO_CALL_MEMBER(
                        OpenSHC::Synchrony::GameSynchronyState_Func::disconnectDPlay, (&DAT_GameSynchronyState))();
                    MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::initializeMultiplayerLobby,
                        (&DAT_GameSynchronyState))();
                    MACRO_CALL_MEMBER(OpenSHC::UI::MenuModalComposition_Func::activateModalDialog,
                        (&DAT_MenuModalComposition1))(OpenSHC::UI::Enums::MMT_CHOOSE_NETWORK_SERVICE_PROVIDER, FALSE);
                    break;
                }
                case OpenSHC::UI::Multiplayer::FNSBP_JOIN:
                    if (DAT_GameSynchronyState.scrollBarIndex == -1) {
                        break;
                    }
                    MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::fetchSessionGUID,
                        (&DAT_GameSynchronyState))(&DPLAY_CurrentSessionGUID);
                    if (MACRO_CALL_MEMBER(
                            OpenSHC::Synchrony::GameSynchronyState_Func::initializeDirectPlayAndCreateOrJoinSession,
                            (&DAT_GameSynchronyState))(TRUE)
                        >= 0) {
                        DPSESSIONDESC2 description;
                        MACRO_CALL(OpenSHC::OS_Func::_memset)(&description, 0, sizeof(description));
                        description.dwSize = sizeof(description);
                        description.guidApplication = GUID_APP;
                        DAT_GameSynchronyState.DPLAYX_4A->EnumSessions(&description, 0,
                            MACRO_CALL(OpenSHC::Synchrony_Func::EnumSessionsCallback_addSession_async), NULL,
                            OpenSHC::DirectPlay::ESFE_ASYNC_ENUMERATION_STOP);
                        MACRO_CALL_MEMBER(OpenSHC::UI::MenuModalComposition_Func::activateModalDialog,
                            (&DAT_MenuModalComposition1))(OpenSHC::UI::Enums::MMT_NONE, FALSE);
                        DAT_GameSynchronyState.field_0x106ee4 = 1;
                        DAT_GameCore.menuTabToSwitchTo.tabType = 0;
                        MACRO_CALL_MEMBER(OpenSHC::Game::GameCore_Func::switchToMenuView, (&DAT_GameCore))(
                            OpenSHC::UI::Enums::MVT_LOBBY_MENU, 0);
                        MACRO_CALL(OpenSHC::UI::MenuItems::LobbyMenu_Func::InitSkirmishLobbyData)();
                        Menu_LobbyMenu.thousand = 0;
                        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::waitForMultiplayerHost,
                            (&DAT_GameSynchronyState))();
                        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::queueCommand,
                            (&DAT_GameSynchronyState))(OpenSHC::Synchrony::GCT_ASK_FOR_SLOT_ASSIGNMENT);
                        MACRO_CALL_MEMBER(OpenSHC::Input::MouseState_Func::resetMouseState2, (&DAT_MouseState))();
                    } else {
                        DPSESSIONDESC2 description;
                        MACRO_CALL(OpenSHC::OS_Func::_memset)(&description, 0, sizeof(description));
                        description.dwSize = sizeof(description);
                        description.guidApplication = GUID_APP;
                        if (DAT_GameSynchronyState.DPLAYX_4A != NULL) {
                            DAT_GameSynchronyState.DPLAYX_4A->EnumSessions(&description, 0,
                                MACRO_CALL(OpenSHC::Synchrony_Func::EnumSessionsCallback_addSession_async), NULL,
                                OpenSHC::DirectPlay::ESFE_ASYNC_ENUMERATION_STOP);
                        }
                        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::disconnectDPlay,
                            (&DAT_GameSynchronyState))();
                        MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::initializeMultiplayerLobby,
                            (&DAT_GameSynchronyState))();
                        MACRO_CALL_MEMBER(OpenSHC::UI::MenuModalComposition_Func::activateModalDialog,
                            (&DAT_MenuModalComposition1))(
                            OpenSHC::UI::Enums::MMT_CHOOSE_NETWORK_SERVICE_PROVIDER, FALSE);
                        MACRO_CALL_MEMBER(OpenSHC::Input::MouseState_Func::resetMouseState2, (&DAT_MouseState))();
                    }
                    break;
                }
            }

        }
    }
}
}
