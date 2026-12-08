// Native bugfixes for the best-version branch.
//
// The original game code is the default. A fix is compiled only when the build defines OPENSHC_FIXES=1
// (cmake -DOPENSHC_FIXES=ON). Without it this header defines nothing but OPENSHC_FIXES=0, so the byte-matching
// build of every function stays exactly as it is on main.
//
// A fix sits inside the reimplemented function, next to the original code it replaces:
//
//     #include "core/Fixes.hpp"
//     ...
//     #if OPENSHC_FIXES
//         if (OPENSHC_FIX_ACTIVE(LADDER_CLIMB)) {
//             // Fix: <what the original does wrong, in one or two sentences>
//             ...
//         }
//         else
//     #endif
//         {
//             // original code, unchanged
//         }
//
// Rules:
// - Register the fix in src/core/FixList.hpp first.
// - The original code path stays unchanged and in place, so switching a fix off at runtime gives back the original
//   behaviour, and building with OPENSHC_FIXES=OFF still gives 100% in reccmp.
// - Keep the fix small and say in a comment what the original does wrong. Name the UCP change it replaces.
// - A fix only works in the DLL when the function it lives in is hooked, i.e. its resolver is enabled in the build.

#pragma once

#ifndef OPENSHC_FIXES
#define OPENSHC_FIXES 0
#endif

#if OPENSHC_FIXES

namespace OpenSHC {
namespace Fixes {

    enum FixId {
#define OPENSHC_FIX_ENTRY(ID, KEY, KIND, DEFAULT) ID,
#include "core/FixList.hpp"
#undef OPENSHC_FIX_ENTRY
        FIX_COUNT
    };

    enum FixKind { BUG, BEHAVIOUR };

    struct FixInfo {
        char const* key;
        FixKind kind;
        bool defaultEnabled;
    };

    // Indexed by FixId. Each fix starts at its DEFAULT from FixList.hpp.
    extern bool enabled[FIX_COUNT];
    extern FixInfo const info[FIX_COUNT];

    // Switches a fix by its option key; returns false when the key is unknown.
    bool setEnabled(char const* key, bool value);

} // namespace Fixes
} // namespace OpenSHC

#define OPENSHC_FIX_ACTIVE(ID) (::OpenSHC::Fixes::enabled[::OpenSHC::Fixes::ID])

#endif
