#include "core/Fixes.hpp"

#if OPENSHC_FIXES

#include <string.h>

namespace OpenSHC {
namespace Fixes {

    bool enabled[FIX_COUNT] = {
#define OPENSHC_FIX_ENTRY(ID, KEY, KIND) true,
#include "core/FixList.hpp"
#undef OPENSHC_FIX_ENTRY
    };

    FixInfo const info[FIX_COUNT] = {
#define OPENSHC_FIX_ENTRY(ID, KEY, KIND) { KEY, KIND },
#include "core/FixList.hpp"
#undef OPENSHC_FIX_ENTRY
    };

    bool setEnabled(char const* key, bool value)
    {
        for (int i = 0; i < FIX_COUNT; i++) {
            if (strcmp(info[i].key, key) == 0) {
                enabled[i] = value;
                return true;
            }
        }
        return false;
    }

} // namespace Fixes
} // namespace OpenSHC

#endif
