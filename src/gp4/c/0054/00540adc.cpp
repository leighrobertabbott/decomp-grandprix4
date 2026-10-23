#include <gp4/gp4.h>
#include <gp4/flags.h>

// `pushal`; stores the result of 0x005419ea in [0x0083080c], asks 0x00541ca5 for slot 1 and passes both
// to the stdcall routine 0x004fd7d0 (pushed: the second value first, then [0x0083080c]); `popal`
// restores every register but not the flags, which stay those the stdcall routine leaves.
// FUNCTION: GP4 0x00540adc
void __cdecl FUN_00540adc(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    gp4::call_regs(0x005419ea, c);
    GP4_GLOBAL(uint32_t, 0x0083080c) = c.eax;
    c.eax = 1u;
    gp4::call_regs(0x00541ca5, c);
    const uint32_t args[2] = {GP4_GLOBAL(uint32_t, 0x0083080c), c.eax};
    gp4::call_regs_stdcall(0x004fd7d0, c, args);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00540adc, FUN_00540adc, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=slots_00541d5a")
