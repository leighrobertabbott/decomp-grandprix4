#include <gp4/gp4.h>

// When the byte flag at 0x00663aa0 is set, resets the state words at 0x00a96a84, 0x00a96a80, 0x00a96a8c and
// 0x00a96a90 to 0 and copies the byte at 0x007c2ea9 into the dword at 0x00a95db4.
// FUNCTION: GP4 0x004e50e0
void __cdecl FUN_004e50e0() {
    if (GP4_GLOBAL(uint8_t, 0x00663aa0) != 0) {
        GP4_GLOBAL(uint32_t, 0x00a96a84) = 0;
        GP4_GLOBAL(uint32_t, 0x00a95db4) = GP4_GLOBAL(uint8_t, 0x007c2ea9);
        GP4_GLOBAL(uint8_t, 0x00a96a80) = 0;
        GP4_GLOBAL(uint8_t, 0x00a96a8c) = 0;
        GP4_GLOBAL(uint8_t, 0x00a96a90) = 0;
    }
}
GP4_IMPL(0x004e50e0, FUN_004e50e0, "cdecl() -> void; globals=fuzz:i32; gfields={0x00663aa0:u8{=0,1,5}, 0x007c2ea9:u8}")
