#include "../Commands.func.hpp"

#include "OpenSHC/Synchrony/GameSynchronyState.func.hpp"
#include "OpenSHC/UI/DisplayElements.func.hpp"
#include "OpenSHC/Synchrony/GameCommandScheduling.hpp"
#include "OpenSHC/UI/Enums/DisplayElementID.hpp"

#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"

namespace OpenSHC {
namespace Synchrony {

    // FUNCTION: STRONGHOLDCRUSADER 0x0048FC20
    void Commands::ResyncStartCS_CS_Sub()
    {
        DAT_GameSynchronyState.DAT_CommandSize = 8;
        if (DAT_GameSynchronyState.DAT_CommandActionPlan == OpenSHC::Synchrony::GCS_SCHEDULE_AND_SEND) {
            DAT_GameSynchronyState
                .DAT_GameCommandArray[DAT_GameSynchronyState.DAT_CurrentGameCommandID]
                .time += 30;
            return;
        }
        if (DAT_GameSynchronyState.DAT_CommandActionPlan != OpenSHC::Synchrony::GCS_EXECUTE) {
            return;
        }
        DAT_GameSynchronyState.syncStatus = 10;
        MACRO_CALL_MEMBER(
            OpenSHC::Synchrony::GameSynchronyState_Func::recomputeHashesAndSendResync, (&DAT_GameSynchronyState))(1);
        DAT_GameSynchronyState.resyncStartTime = timeGetTime();
        DAT_GameSynchronyState.currentPacketTotalSize = 0;
        DAT_GameSynchronyState.connectionInfoExpanded = FALSE;
        MACRO_CALL(OpenSHC::UI::DisplayElements_Func::CheckDisplayElementByIDAndSetForUnlimitedDisplay)(
            OpenSHC::UI::Enums::DEID_SOME_MULTIPLAYER_INFO_Unk_19, 1);
        DAT_GameSynchronyState.field_0xbe8 = DAT_GameSynchronyState.resyncStartTime;
        DAT_GameSynchronyState.announcementReceiveTime = DAT_GameSynchronyState.resyncStartTime;
        DAT_GameSynchronyState.announcementReceivedBool = FALSE;
    }

}
}
