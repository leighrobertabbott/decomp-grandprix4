#include <gp4/gp4.h>

// Initialises the block of globals at 0x0066b300..0x0066b334 (three 5-dword groups followed by three zeros): the
// pointer stored at 0x0066a664 plus 0xf1, 0x125, 0x159 and 0x18d goes to 0x0066b300, 0x0066b30c, 0x0066b318 and
// 0x0066b324; the dwords at 0x0066b308/14/20 get 0x1a6, 0x1a7, 0x1a8; 0x0066b304/10/1c/28 get 3; 0x0066b32c/30/34
// are cleared.
// FUNCTION: GP4 0x00502e10
void __cdecl FUN_00502e10() {
    const uint32_t source = GP4_GLOBAL(uint32_t, 0x0066a664);
    GP4_GLOBAL(uint32_t, 0x0066b308) = 0x1a6;
    GP4_GLOBAL(uint32_t, 0x0066b314) = 0x1a7;
    GP4_GLOBAL(uint32_t, 0x0066b320) = 0x1a8;
    GP4_GLOBAL(uint32_t, 0x0066b30c) = source + 0x125;
    GP4_GLOBAL(uint32_t, 0x0066b300) = source + 0xf1;
    GP4_GLOBAL(uint32_t, 0x0066b324) = source + 0x18d;
    GP4_GLOBAL(uint32_t, 0x0066b304) = 3;
    GP4_GLOBAL(uint32_t, 0x0066b310) = 3;
    GP4_GLOBAL(uint32_t, 0x0066b318) = source + 0x159;
    GP4_GLOBAL(uint32_t, 0x0066b31c) = 3;
    GP4_GLOBAL(uint32_t, 0x0066b328) = 3;
    GP4_GLOBAL(uint32_t, 0x0066b32c) = 0;
    GP4_GLOBAL(uint32_t, 0x0066b330) = 0;
    GP4_GLOBAL(uint32_t, 0x0066b334) = 0;
}
GP4_IMPL(0x00502e10, FUN_00502e10, "cdecl() -> void; globals=fuzz:i32")
