#include <gp4/gp4.h>
#include <gp4/flags.h>

// Posts the message 0x407 (wparam = lparam = 0) to the window handle in [0x00b1c7f0] through 0x0046ae90
// (stdcall, four arguments), then calls the Sleep thunk 0x005a48ca with 4 (milliseconds). pushal/popal
// keep every register; the flags are whatever the Sleep call leaves.
// FUNCTION: GP4 0x00549e2c
void __cdecl FUN_00549e2c(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    const uint32_t postArgs[4] = {GP4_GLOBAL(uint32_t, 0x00b1c7f0), 0x407u, 0u, 0u};
    gp4::call_regs_stdcall(0x0046ae90, c, postArgs);
    const uint32_t sleepArgs[1] = {4u};
    gp4::call_regs_stdcall(0x005a48ca, c, sleepArgs);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00549e2c, FUN_00549e2c, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32; emu=skip:win32 PeekMessageA")
