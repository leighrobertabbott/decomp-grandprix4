#include <gp4/gp4.h>

// Stores the low byte of the argument at 0x00abc0fc and, when the dword at 0x00abc07c is set, sends the
// argument and the flag at 0x00828168 (as 0/1) through FUN_005b4df0.
// FUNCTION: GP4 0x00503670
void __stdcall FUN_00503670(int32_t value) {
    GP4_GLOBAL(uint8_t, 0x00abc0fc) = (uint8_t)value;
    if (GP4_GLOBAL(uint32_t, 0x00abc07c) != 0) {
        int32_t flag = 0;
        if (GP4_GLOBAL(uint8_t, 0x00828168) != 0) {
            flag = 1;
        }
        gp4::cdecl_<0x005b4df0, void>(value, flag);
    }
}
GP4_IMPL(0x00503670, FUN_00503670, "stdcall(u32) -> void; gfields={0x00abc07c:u32{=0,1}, 0x00828168:u8{=0,1,2}, 0x00b2dd0c:nptr[0x2800]:bytes}")
