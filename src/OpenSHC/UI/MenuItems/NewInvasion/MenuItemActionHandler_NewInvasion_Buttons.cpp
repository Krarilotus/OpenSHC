#include "../NewInvasion.func.hpp"

#include "OpenSHC/Map/MapPropertiesState.func.hpp"
#include "OpenSHC/Text/UserTextHandler.func.hpp"
#include "OpenSHC/UI/MenuModalComposition.func.hpp"
#include "OpenSHC/Text/TextArrayIndexType.hpp"
#include "OpenSHC/UI/Enums/MenuModalType.hpp"

#include "OpenSHC/Globals/DAT_MapPropertiesState.hpp"
#include "OpenSHC/Globals/DAT_MenuModalComposition1.hpp"
#include "OpenSHC/Globals/DAT_UserTextHandlerState.hpp"

#include <stdlib.h>

namespace OpenSHC {
namespace UI {
    namespace MenuItems {

        // FUNCTION: STRONGHOLDCRUSADER 0x004BF760
        void NewInvasion::MenuItemActionHandler_NewInvasion_Buttons(int button, ...)
        {
            switch (button) {
            case 19:
                // Delete the event, then close the dialog as OK does.
                MACRO_CALL_MEMBER(OpenSHC::Map::MapPropertiesState_Func::removeEventAtIndex,
                    (&DAT_MapPropertiesState))(DAT_MapPropertiesState.currentEventID);
                MACRO_CALL_MEMBER(OpenSHC::UI::MenuModalComposition_Func::activateModalDialog,
                    (&DAT_MenuModalComposition1))(OpenSHC::UI::Enums::MMT_NONE, FALSE);
                MACRO_CALL_MEMBER(
                    OpenSHC::Map::MapPropertiesState_Func::sortEventsByDate, (&DAT_MapPropertiesState))();
                MACRO_CALL_MEMBER(OpenSHC::Text::UserTextHandler_Func::resetToTextIndex, (&DAT_UserTextHandlerState))(
                    OpenSHC::Text::TAIT_UNKNOWN_15);
                return;
            case 37:
                // OK: take the year typed in, also for the message, count the units, close the dialog and keep the
                // events in date order.
                DAT_MapPropertiesState.scenarioEvents[DAT_MapPropertiesState.currentEventID]
                    .header.year = atol(MACRO_CALL_MEMBER(OpenSHC::Text::UserTextHandler_Func::getTextArrayPointer,
                    (&DAT_UserTextHandlerState))(OpenSHC::Text::TAIT_UNKNOWN_11));
                DAT_MapPropertiesState.scenarioEvents[DAT_MapPropertiesState.currentEventID]
                    .data.invasion.messageYear
                    = DAT_MapPropertiesState.scenarioEvents[DAT_MapPropertiesState.currentEventID]
                          .header.year;
                DAT_MapPropertiesState.scenarioEvents[DAT_MapPropertiesState.currentEventID]
                    .data.invasion.totalUnitCount = 0;
                // fixme: 25 is one past unitCountsPerUnitType (24), so the sum also adds invasionPoint
                for (int i = 0; i < 25; ++i) {
                    DAT_MapPropertiesState.scenarioEvents[DAT_MapPropertiesState.currentEventID]
                        .data.invasion.totalUnitCount
                        += DAT_MapPropertiesState
                               .scenarioEvents[DAT_MapPropertiesState.currentEventID]
                               .data.invasion.unitCountsPerUnitType[i];
                }
                MACRO_CALL_MEMBER(OpenSHC::UI::MenuModalComposition_Func::activateModalDialog,
                    (&DAT_MenuModalComposition1))(OpenSHC::UI::Enums::MMT_NONE, FALSE);
                MACRO_CALL_MEMBER(
                    OpenSHC::Map::MapPropertiesState_Func::sortEventsByDate, (&DAT_MapPropertiesState))();
                MACRO_CALL_MEMBER(OpenSHC::Text::UserTextHandler_Func::resetToTextIndex, (&DAT_UserTextHandlerState))(
                    OpenSHC::Text::TAIT_UNKNOWN_15);
                return;
            case -1:
                // The month button, from December back to January.
                ++DAT_MapPropertiesState.scenarioEvents[DAT_MapPropertiesState.currentEventID]
                      .header.month;
                if (DAT_MapPropertiesState.scenarioEvents[DAT_MapPropertiesState.currentEventID]
                        .header.month
                    >= 12) {
                    DAT_MapPropertiesState.scenarioEvents[DAT_MapPropertiesState.currentEventID]
                        .header.month = 0;
                }
                return;
            case 221:
                // "Crusader."
                DAT_MapPropertiesState.scenarioEvents[DAT_MapPropertiesState.currentEventID]
                    .data.invasion.crusaderArabian = 0;
                return;
            case 222:
                // "Arabian."
                DAT_MapPropertiesState.scenarioEvents[DAT_MapPropertiesState.currentEventID]
                    .data.invasion.crusaderArabian = 1;
                return;
            case 87:
                // "Other"
                DAT_MapPropertiesState.scenarioEvents[DAT_MapPropertiesState.currentEventID]
                    .data.invasion.crusaderArabian = 4;
                return;
            }
        }

    }
}
}
