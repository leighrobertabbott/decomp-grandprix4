#include <gp4/gp4.h>
#include <gp4/flags.h>

// Wait loop (twin of 0x0054a848 with the opposite latch test): while the mode byte 0x007aafd3 is 0xff and the byte
// 0x007aafd9 is also 0xff, runs 0x0054ac83 and then 0x0054a2c3. Exits with the flags of a final
// `cmp byte [0x7aafd3], 0xff`; registers come back as the callees leave them.
// FUNCTION: GP4 0x0054a86e
void __cdecl FUN_0054a86e(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    for (;;) {
        const uint32_t mode = GP4_GLOBAL(uint8_t, 0x007aafd3);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
        if (mode < 0xffu) {
            break;
        }
        const uint32_t latch = GP4_GLOBAL(uint8_t, 0x007aafd9);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(latch, 0xffu));
        if (latch != 0xffu) {
            break;
        }
        gp4::call_regs(0x0054ac83, c);
        gp4::call_regs(0x0054a2c3, c);
    }
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(GP4_GLOBAL(uint8_t, 0x007aafd3), 0xffu));
    *r = c;
}
GP4_IMPL(0x0054a86e, FUN_0054a86e, "regs(eax:u32, edx:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=state_0054b978+mode_007aafd3; emu=skip:win32 PeekMessageA")
