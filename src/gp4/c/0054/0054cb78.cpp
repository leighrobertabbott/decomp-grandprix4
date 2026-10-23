#include <gp4/gp4.h>

// `mov eax, [0x00833f40]; ret`: returns the 32-bit global in eax. Hand-written callers keep their other
// registers across the call, so this is written in the registers convention: only eax changes.
// FUNCTION: GP4 0x0054cb78
void __cdecl FUN_0054cb78(gp4::Regs* r) {
    r->eax = GP4_GLOBAL(uint32_t, 0x00833f40);
}
GP4_IMPL(0x0054cb78, FUN_0054cb78, "regs() -> (eax); globals=fuzz:i32")
