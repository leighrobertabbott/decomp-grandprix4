#include <gp4/gp4.h>
#include <gp4/flags.h>

// Steps the link-wait counter: in link mode (byte [0x007aafd3] == 0xff) the packet sender 0x0054a7b8 runs and the
// wait is polled with 0x0054a2c3; otherwise the byte [0x0082fd6c] advances by the byte [0x0082fd6d] (al = the step,
// flags of the `add`) and 0x0054eb70 runs. Either way the flags end as `cmp byte [0x7aafd3], 0xff`; registers come
// back as the last callee leaves them.
// FUNCTION: GP4 0x0054a78b
void __cdecl FUN_0054a78b(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    const uint32_t mode = GP4_GLOBAL(uint8_t, 0x007aafd3);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
    if (mode == 0xffu) {
        gp4::call_regs(0x0054a7b8, c);
        gp4::call_regs(0x0054a2c3, c);
    } else {
        const uint32_t step = GP4_GLOBAL(uint8_t, 0x0082fd6d);
        c.eax = (c.eax & 0xffffff00u) | step;
        const uint32_t counter = GP4_GLOBAL(uint8_t, 0x0082fd6c);
        GP4_GLOBAL(uint8_t, 0x0082fd6c) = static_cast<uint8_t>(counter + step);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add8(counter, step));
        gp4::call_regs(0x0054eb70, c);
    }
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(GP4_GLOBAL(uint8_t, 0x007aafd3), 0xffu));
    *r = c;
}
GP4_IMPL(0x0054a78b, FUN_0054a78b, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_0054eaf7+links_0054eaf7+tail_0054eb10+state_0054b978+mode_007aafd3; emu=skip:win32 PeekMessageA")
