#include <gp4/gp4.h>

// `mov eax, [0x007ad87c]; ret`: returns the 32-bit global in eax. Hand-written callers keep their other
// registers across the call, so this is written in the registers convention: only eax changes.
// FUNCTION: GP4 0x00530774
void __cdecl FUN_00530774(gp4::Regs* r) {
    r->eax = GP4_GLOBAL(uint32_t, 0x007ad87c);
}
GP4_IMPL(0x00530774, FUN_00530774, "regs() -> (eax); globals=fuzz:i32")
