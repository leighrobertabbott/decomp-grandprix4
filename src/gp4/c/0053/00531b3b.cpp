#include <gp4/gp4.h>

// FUNCTION: GP4 0x00531b3b
// A bare `ret`: every register and flag comes back as the caller passed it (the frame-cell caller
// 0x0052822a goes on to read edx, its cell pointer, after the call).
void __cdecl FUN_00531b3b(gp4::Regs* r) {
    (void)r;
}
GP4_IMPL(0x00531b3b, FUN_00531b3b, "regs(edx:u32) -> (edx)")
