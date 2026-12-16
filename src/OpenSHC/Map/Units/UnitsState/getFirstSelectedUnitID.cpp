#include "../UnitsState.func.hpp"

#include "OpenSHC/Synchrony/GameSynchronyState.func.hpp"
#include "OpenSHC/Synchrony/GameCommandType.hpp"

#include "OpenSHC/Globals/DAT_GameSynchronyState.hpp"
#include "OpenSHC/Globals/DAT_TribesState.hpp"

namespace OpenSHC {
namespace Map {
    namespace Units {

        // FUNCTION: STRONGHOLDCRUSADER 0x00535DF0
        void UnitsState::getFirstSelectedUnitID(int unitID)
        {
            DAT_GameSynchronyState.DAT_GameCommandParam0 = unitID;
            DAT_GameSynchronyState.DAT_GameCommandParam1 = DAT_TribesState.DAT_CurrentTribeID;
            MACRO_CALL_MEMBER(OpenSHC::Synchrony::GameSynchronyState_Func::queueCommand, (&DAT_GameSynchronyState))(
                OpenSHC::Synchrony::GCT_SELECT_SIEGE_ENGINE);
        }

    }
}
}
