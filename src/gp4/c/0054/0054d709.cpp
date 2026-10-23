#include <gp4/gp4.h>

// FUNCTION: GP4 0x0054d709
// A bare `ret`: every register and flag comes back as the caller passed it (the callers at
// 0x539f53.. go on to read eax).
void __cdecl FUN_0054d709(gp4::Regs* r) {
    (void)r;
}
GP4_IMPL(0x0054d709, FUN_0054d709, "regs(eax:u32) -> (eax)")
