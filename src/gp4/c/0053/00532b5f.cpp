#include <gp4/gp4.h>

// `call 0x00541f89 ; call 0x005420a8 ; ret`: two calls in sequence; registers and flags each call leaves
// carry into the next and everything comes back from the second call.
// FUNCTION: GP4 0x00532b5f
void __cdecl FUN_00532b5f(gp4::Regs* r) {
    gp4::call_regs(0x00541f89, *r);
    gp4::call_regs(0x005420a8, *r);
}
GP4_IMPL(0x00532b5f, FUN_00532b5f, "regs() -> (eax, ecx, esi, edi, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=dlog_00537f02+sort_00542224+sortkeys_005421e5+recs_005438a0+cur_00543942+dl_005420a8")
