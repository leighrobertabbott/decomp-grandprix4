#include <gp4/gp4.h>

// Sets the mode byte 0x00824649 to 0x0f (`mov byte ptr [0x824649], 0xf; ret`).
// FUNCTION: GP4 0x0052da09
void __cdecl FUN_0052da09(gp4::Regs* r) {
    (void)r;
    GP4_GLOBAL(uint8_t, 0x00824649) = 0x0fu;
}
GP4_IMPL(0x0052da09, FUN_0052da09, "regs() -> (); globals=fuzz:i32")
