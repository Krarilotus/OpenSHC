// State of the LADDER_CLIMB fix (ucp2-legacy/o_fix_ladderclimb), shared by setDestinationForUnit,
// processUnitMove, exitLadder and unitClimbing. Compiled only with OPENSHC_FIXES, see src/core/Fixes.hpp.

#pragma once

#include "core/Fixes.hpp"

#if OPENSHC_FIXES

namespace OpenSHC {
namespace Map {
    namespace Units {
        namespace LadderClimbFix {

            // the length of UnitsState::units
            int const UNIT_SLOTS = 2500;

            // The destination of a unit's last order that leads into another area, i.e. over a ladder.
            struct Destination {
                int x;
                int y;
                // the next end of a path keeps destinationX_2Unk/Y_2Unk instead of overwriting them
                bool keepDestination;
            };

            // One table for all files that use it (a static local of an inline function exists once).
            inline Destination* destinations()
            {
                static Destination table[UNIT_SLOTS];
                return table;
            }

        }
    }
}
}

#endif
