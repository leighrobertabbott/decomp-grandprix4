#include <gp4/gp4.h>
#include <gp4/flags.h>

// pushal wrapper: runs 0x0053ee17, then posts the window message 0x112 (WM_SYSCOMMAND) with wparam 0xf020
// (SC_MINIMIZE) and lparam 0 to the window handle in [0x00b1c7f0] through the stdcall wrapper 0x0046ae90.
// popal restores every register; the flags are those 0x0046ae90 leaves.
// FUNCTION: GP4 0x0053d77a
void __cdecl FUN_0053d77a(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x0053ee17, c);
    const uint32_t args[4] = {GP4_GLOBAL(uint32_t, 0x00b1c7f0), 0x112u, 0xf020u, 0u};
    gp4::call_regs_stdcall(0x0046ae90, c, args);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0053d77a, FUN_0053d77a, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32; emu=skip:win32 PeekMessageA")
