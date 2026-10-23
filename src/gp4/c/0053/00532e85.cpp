#include <gp4/gp4.h>

// `call 0x0052acfa ; call 0x0052acb7 ; ret`: two calls in sequence; only the flags of the second call come
// back (neither changes a register).
// FUNCTION: GP4 0x00532e85
void __cdecl FUN_00532e85(gp4::Regs* r) {
    gp4::call_regs(0x0052acfa, *r);
    gp4::call_regs(0x0052acb7, *r);
}
GP4_IMPL(0x00532e85, FUN_00532e85, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32")
