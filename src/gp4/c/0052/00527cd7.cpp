#include <gp4/gp4.h>

// FUNCTION: GP4 0x00527cd7
// Sets the carry flag (`stc; ret`); every other flag and register is untouched.
void __cdecl FUN_00527cd7(gp4::Regs* r) {
    r->eflags |= 1u;
}
GP4_IMPL(0x00527cd7, FUN_00527cd7, "regs() -> (cf)")
