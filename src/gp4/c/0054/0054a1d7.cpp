#include <gp4/gp4.h>

// FUNCTION: GP4 0x0054a1d7
// A bare `ret`: every register and flag comes back as the caller passed it (the caller at
// 0x52d436 goes on to read eax).
void __cdecl FUN_0054a1d7(gp4::Regs* r) {
    (void)r;
}
GP4_IMPL(0x0054a1d7, FUN_0054a1d7, "regs(eax:u32) -> (eax)")
