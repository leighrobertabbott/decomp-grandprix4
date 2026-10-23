#include <gp4/gp4.h>

// FUNCTION: GP4 0x0054d70a
// A bare `ret`: every register and flag comes back as the caller passed it (the callers at
// 0x52aa3f.. go on to read eax).
void __cdecl FUN_0054d70a(gp4::Regs* r) {
    (void)r;
}
GP4_IMPL(0x0054d70a, FUN_0054d70a, "regs(eax:u32) -> (eax)")
