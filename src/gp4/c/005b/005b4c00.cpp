#include <gp4/gp4.h>

// When the object pointer at 0x00b2dd0c is set, hands `index` to 0x005b77b0 (control table lookup that
// releases an entry of kind 4; returns 1 or 0); returns 0 otherwise.
// FUNCTION: GP4 0x005b4c00
uint8_t __cdecl FUN_005b4c00(int32_t index) {
    if (GP4_GLOBAL(void*, 0x00b2dd0c) == nullptr) {
        return 0;
    }
    return gp4::stdcall_<0x005b77b0, uint8_t>(index);
}
GP4_IMPL(0x005b4c00, FUN_005b4c00, "cdecl(i32[0..0x38]) -> u8; gfields={0x00b2dd0c:nptr[0x58]:bytes, 0x00b471c4:ptr[0x100]:{0x10*57/4:nptr[0x40]:{0:u32{=0x005fa5b8}, 4:u32{=4,4,5}, 0x20:i32[-1..4], 0x28:nptr[0x20]:u32{=0,1,2,3,4,5,6,7}}}, 0x00b36b0c*8/4:nptr[0x10]:{0:u32{=0,0x12345678}}, 0x00b3ab10:i32[0..40]}")
