#include <gp4/gp4.h>

// Copies the four dwords at 0x0064ae50..0x0064ae5c (a, b, c, d) into the 17-dword table at
// 0x00a64c18..0x00a64c58, slot by slot in the pattern c, d, a, c, c, a, b, c, d, b, c, a, d, b, c, d, a.
// FUNCTION: GP4 0x004aa1d0
void __cdecl FUN_004aa1d0() {
    const uint32_t c = GP4_GLOBAL(uint32_t, 0x0064ae58);
    const uint32_t d = GP4_GLOBAL(uint32_t, 0x0064ae5c);
    const uint32_t a = GP4_GLOBAL(uint32_t, 0x0064ae50);
    const uint32_t b = GP4_GLOBAL(uint32_t, 0x0064ae54);
    GP4_GLOBAL(uint32_t, 0x00a64c18) = c;
    GP4_GLOBAL(uint32_t, 0x00a64c30) = b;
    GP4_GLOBAL(uint32_t, 0x00a64c3c) = b;
    GP4_GLOBAL(uint32_t, 0x00a64c4c) = b;
    GP4_GLOBAL(uint32_t, 0x00a64c1c) = d;
    GP4_GLOBAL(uint32_t, 0x00a64c20) = a;
    GP4_GLOBAL(uint32_t, 0x00a64c24) = c;
    GP4_GLOBAL(uint32_t, 0x00a64c28) = c;
    GP4_GLOBAL(uint32_t, 0x00a64c2c) = a;
    GP4_GLOBAL(uint32_t, 0x00a64c34) = c;
    GP4_GLOBAL(uint32_t, 0x00a64c38) = d;
    GP4_GLOBAL(uint32_t, 0x00a64c40) = c;
    GP4_GLOBAL(uint32_t, 0x00a64c44) = a;
    GP4_GLOBAL(uint32_t, 0x00a64c48) = d;
    GP4_GLOBAL(uint32_t, 0x00a64c50) = c;
    GP4_GLOBAL(uint32_t, 0x00a64c54) = d;
    GP4_GLOBAL(uint32_t, 0x00a64c58) = a;
}
GP4_IMPL(0x004aa1d0, FUN_004aa1d0, "cdecl() -> void; globals=fuzz:i32")
