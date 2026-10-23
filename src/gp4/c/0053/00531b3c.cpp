#include <gp4/gp4.h>

// FUNCTION: GP4 0x00531b3c
// A bare `ret`: every register and flag comes back as the caller passed it (the caller at
// 0x53e25f goes on to read eax).
void __cdecl FUN_00531b3c(gp4::Regs* r) {
    (void)r;
}
GP4_IMPL(0x00531b3c, FUN_00531b3c, "regs(eax:u32) -> (eax)")
