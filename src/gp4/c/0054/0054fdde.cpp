#include <gp4/gp4.h>
#include <gp4/flags.h>

// `pushal`; esi = the scale-box record pointer [0x0083e69e]. When it is null the routine ends with the
// flags of `or esi, esi`. Otherwise it runs the stdcall routine 0x00503980 (one argument: the record)
// between a pushal/popal pair (the registers come back, the flags stay those the callee left), then
// 0x0054fe11 and 0x00549e2c, which keep the registers; `popal` restores every register.
// FUNCTION: GP4 0x0054fdde
void __cdecl FUN_0054fdde(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.esi = GP4_GLOBAL(uint32_t, 0x0083e69e);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.esi));
    if (c.esi != 0u) {
        gp4::Regs s = c;
        const uint32_t args[1] = {c.esi};
        gp4::call_regs_stdcall(0x00503980, s, args);
        c.eflags = s.eflags;
        gp4::call_regs(0x0054fe11, c);
        gp4::call_regs(0x00549e2c, c);
    }
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0054fdde, FUN_0054fdde, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_00549db9; gfields={0x0083e69e:nptr[16]:layout=box_0054fe11}; emu=skip:win32 PeekMessageA")
