#include <gp4/gp4.h>

// Re-sends the stored byte at 0x00abc0fc and the flag at 0x00828168 (as 0/1) through FUN_005b4df0 when
// the dword at 0x00abc07c is set.
// FUNCTION: GP4 0x005036b0
void __cdecl FUN_005036b0(void) {
    if (GP4_GLOBAL(uint32_t, 0x00abc07c) != 0) {
        int32_t flag = 0;
        if (GP4_GLOBAL(uint8_t, 0x00828168) != 0) {
            flag = 1;
        }
        gp4::cdecl_<0x005b4df0, void>((int32_t)GP4_GLOBAL(uint8_t, 0x00abc0fc), flag);
    }
}
GP4_IMPL(0x005036b0, FUN_005036b0, "cdecl() -> void; gfields={0x00abc07c:u32{=0,1}, 0x00abc0fc:u8, 0x00828168:u8{=0,1,2}, 0x00b2dd0c:nptr[0x2800]:bytes}")
