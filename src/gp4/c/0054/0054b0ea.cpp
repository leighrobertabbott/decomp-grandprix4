#include <gp4/gp4.h>
#include <gp4/flags.h>

// When the byte 0x007aafd3 is 0xff: pushal, copies the byte 0x007aafe0 to 0x007a97b2, runs 0x0054ac8b with
// al = 0x12 and then 0x0054a2c3, popal (every register restored; the flags are those 0x0054a2c3 leaves).
// Otherwise returns with the flags of the `cmp byte [0x7aafd3], 0xff`.
// FUNCTION: GP4 0x0054b0ea
void __cdecl FUN_0054b0ea(gp4::Regs* r) {
    const uint32_t mode = GP4_GLOBAL(uint8_t, 0x007aafd3);
    if (mode < 0xffu) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(mode, 0xffu));
        return;
    }
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    GP4_GLOBAL(uint8_t, 0x007a97b2) = GP4_GLOBAL(uint8_t, 0x007aafe0);
    c.eax = (c.eax & 0xffffff00u) | 0x12u;
    gp4::call_regs(0x0054ac8b, c);
    gp4::call_regs(0x0054a2c3, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0054b0ea, FUN_0054b0ea, "regs(eax:u32, edx:u32) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=state_0054b978+mode_007aafd3; emu=skip:win32 PeekMessageA")
