#include <gp4/gp4.h>

// When the object pointer at 0x00b2dd0c is set, returns the answer of 0x005b7980 for `index` (the dword
// at +4 of the object with that index, or 0); 0 when it is not set.
// FUNCTION: GP4 0x005b4d60
uint32_t __cdecl FUN_005b4d60(int32_t index) {
    if (GP4_GLOBAL(void*, 0x00b2dd0c) == nullptr) {
        return 0;
    }
    return gp4::stdcall_<0x005b7980, uint32_t>(index);
}
GP4_IMPL(0x005b4d60, FUN_005b4d60, "cdecl(i32[0..7]) -> u32; globals=fuzz:i32; gfields={0x00b2dd0c:nptr[0x2800]:bytes, 0x00b471c4:ptr[0x100]:{0x10*8/4:nptr[0x40]:bytes}}")
