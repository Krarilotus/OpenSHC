#include "../Unused.func.hpp"

#include "OpenSHC/UI/MenuModalComposition.func.hpp"
#include "OpenSHC/UI/Enums/MenuModalType.hpp"

#include "OpenSHC/Globals/DAT_MenuModalComposition1.hpp"
#include "OpenSHC/Globals/DAT_MenuModalComposition2.hpp"
#include "OpenSHC/Globals/DAT_MouseState.hpp"

namespace OpenSHC {
namespace UI {
    namespace MenuItems {

        // FUNCTION: STRONGHOLDCRUSADER 0x004B1000
        void Unused::MenuItemActionHandler_UnusedWinCondition_DeselectUnk(int unused, ...)
        {
            if (DAT_MouseState.rightClickStart) {
                MACRO_CALL_MEMBER(OpenSHC::UI::MenuModalComposition_Func::activateModalDialog,
                    (&DAT_MenuModalComposition1))(OpenSHC::UI::Enums::MMT_NONE, FALSE);
                if (DAT_MenuModalComposition1.sliderCallbackFunction != NULL) {
                    DAT_MenuModalComposition1.sliderCallbackFunction();
                    DAT_MenuModalComposition1.minus1 = -1;
                }
            }
            if (DAT_MouseState.leftClickStart) {
                if (DAT_MouseState.screenSpaceX >= DAT_MenuModalComposition2.modalMenu.x
                    && DAT_MouseState.screenSpaceX < DAT_MenuModalComposition2.modalMenu.width
                            + DAT_MenuModalComposition2.modalMenu.x
                    && DAT_MouseState.screenSpaceY >= DAT_MenuModalComposition2.modalMenu.y
                    && DAT_MouseState.screenSpaceY < DAT_MenuModalComposition2.modalMenu.height
                            + DAT_MenuModalComposition2.modalMenu.y) {
                    return;
                }
                MACRO_CALL_MEMBER(OpenSHC::UI::MenuModalComposition_Func::activateModalDialog,
                    (&DAT_MenuModalComposition1))(OpenSHC::UI::Enums::MMT_NONE, FALSE);
                if (DAT_MenuModalComposition1.sliderCallbackFunction != NULL) {
                    DAT_MenuModalComposition1.sliderCallbackFunction();
                    DAT_MenuModalComposition1.minus1 = -1;
                }
            }
        }

    }
}
}
