#include <gp4/gp4.h>

// FUNCTION: GP4 0x0054fccb
// `jmp esi`: tail-jumps to the routine whose address is in esi with every register and flag as the
// caller left them; whatever that routine returns is this one's result.
void __cdecl FUN_0054fccb(gp4::Regs* r) {
    gp4::Regs c = *r;
    gp4::call_regs(c.esi, c);
    *r = c;
}
GP4_IMPL(0x0054fccb, FUN_0054fccb, "regs(esi:u32{=0x00531b3b,0x00527d03,0x00545f81}) -> (esi, cf, pf, af, zf, sf, of)")
