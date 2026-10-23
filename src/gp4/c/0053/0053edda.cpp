#include <gp4/gp4.h>

// Stores 0xff into the byte flag at 0x007a9794; registers and flags are untouched.
// FUNCTION: GP4 0x0053edda
void __cdecl FUN_0053edda(gp4::Regs*) {
    GP4_GLOBAL(uint8_t, 0x007a9794) = 0xff;
}
GP4_IMPL(0x0053edda, FUN_0053edda, "regs() -> ()")
