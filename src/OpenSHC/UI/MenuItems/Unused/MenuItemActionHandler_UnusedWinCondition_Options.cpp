#include "../Unused.func.hpp"

#include "OpenSHC/UI/MenuModalComposition.func.hpp"
#include "OpenSHC/UI/Enums/MenuModalType.hpp"

#include "OpenSHC/Globals/DAT_MenuModalComposition1.hpp"

namespace OpenSHC {
namespace UI {
    namespace MenuItems {
        namespace Unused {

            // FUNCTION: STRONGHOLDCRUSADER 0x004B1090
            void MenuItemActionHandler_UnusedWinCondition_Options(int value, ...)
            {
                if (value >= (int)DAT_MenuModalComposition1.mbr_0x64) {
                    return;
                }
                DAT_MenuModalComposition1.sliderValue = value;
                *DAT_MenuModalComposition1.destination = value;
                MACRO_CALL_MEMBER(OpenSHC::UI::MenuModalComposition_Func::activateModalDialog,
                    (&DAT_MenuModalComposition1))(OpenSHC::UI::Enums::MMT_NONE, FALSE);
                if (DAT_MenuModalComposition1.sliderCallbackFunction != NULL) {
                    DAT_MenuModalComposition1.sliderCallbackFunction();
                }
            }

        }
    }
}
}
