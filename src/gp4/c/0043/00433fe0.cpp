#include <gp4/gp4.h>

// FUNCTION: GP4 0x00433fe0
void __cdecl FUN_00433fe0(gp4::Regs* r) {
    r->eax = 0x0062ff6c;
}
GP4_IMPL(0x00433fe0, FUN_00433fe0, "regs() -> (eax)")
