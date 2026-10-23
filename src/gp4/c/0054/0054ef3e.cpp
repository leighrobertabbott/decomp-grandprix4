#include <gp4/gp4.h>

// `mov byte [0x00838e3e], 0; ret`: clears the mode byte. Every register and flag comes back as the caller
// left it (hand-written callers keep ecx/edx across the call), so this is in the registers convention.
// FUNCTION: GP4 0x0054ef3e
void __cdecl FUN_0054ef3e(gp4::Regs* r) {
    (void)r;
    GP4_GLOBAL(uint8_t, 0x00838e3e) = 0u;
}
GP4_IMPL(0x0054ef3e, FUN_0054ef3e, "regs(eax:u32) -> (eax); globals=fuzz:i32")
