#include "../TextureRenderCore.func.hpp"

#include "OpenSHC/IO/LowLevelMemory.func.hpp"

#include "OpenSHC/Globals/DAT_BlendFilterArrays.hpp"
#include "OpenSHC/Globals/DAT_LowLevelMemory.hpp"
#include "OpenSHC/Globals/PTR_ARRAY_00c9a490.hpp"
#include "OpenSHC/Globals/PTR_ARRAY_Unknown_UnitGMHeights.hpp"
#include "OpenSHC/Globals/TGX_RepeatRunHandlers.hpp"
#include "OpenSHC/Globals/TGX_StreamRunHandlers.hpp"

namespace OpenSHC {
namespace UI {
    namespace Drawing {

        // FUNCTION: STRONGHOLDCRUSADER 0x0044CC30
        void TextureRenderCore::clearSomeMemory()
        {
            MACRO_CALL_MEMBER(IO::LowLevelMemory_Func::fillMemory_ByteValue, (&DAT_LowLevelMemory))(
                sizeof(TGX_RepeatRunHandlers), '\0', TGX_RepeatRunHandlers);
            MACRO_CALL_MEMBER(IO::LowLevelMemory_Func::fillMemory_ByteValue, (&DAT_LowLevelMemory))(
                sizeof(TGX_StreamRunHandlers), '\0', TGX_StreamRunHandlers);
            MACRO_CALL_MEMBER(IO::LowLevelMemory_Func::fillMemory_ByteValue, (&DAT_LowLevelMemory))(
                sizeof(PTR_ARRAY_00c9a490), '\0', PTR_ARRAY_00c9a490);
            MACRO_CALL_MEMBER(IO::LowLevelMemory_Func::fillMemory_ByteValue, (&DAT_LowLevelMemory))(
                sizeof(PTR_ARRAY_Unknown_UnitGMHeights), '\0', PTR_ARRAY_Unknown_UnitGMHeights);
            MACRO_CALL_MEMBER(IO::LowLevelMemory_Func::fillMemory_ByteValue, (&DAT_LowLevelMemory))(
                sizeof(DAT_BlendFilterArrays), '\0', &DAT_BlendFilterArrays);
        }

    }
}
}
