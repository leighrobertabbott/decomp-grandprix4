#include <gp4/gp4.h>
#include <gp4/flags.h>

// Counts the active drivers with 0x0052ceef (eax = drivers with bit 7 only, edx = drivers with both bits) and adds
// the two counts. No driver: eax = 0 and the flags are those of `cmp eax, 1`. Exactly one driver: the screen runner
// 0x0053c8c8 runs on the record 0x00827ea1. More than one: it runs only when the byte [0x007ad8b2] is not 0xff
// (otherwise eax = 0). Registers and flags come back as the last step leaves them.
// FUNCTION: GP4 0x0053283c
void __cdecl FUN_0053283c(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    gp4::call_regs(0x0052ceef, c);
    const uint32_t single = c.eax;
    const uint32_t both = c.edx;
    const uint32_t total = single + both;
    c.eax = total;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(single, both));
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(total, 1u));
    bool run = total != 0u;
    if (run && total != 1u) {
        const uint32_t link = GP4_GLOBAL(uint8_t, 0x007ad8b2);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(link, 0xffu));
        if (link == 0xffu) {
            run = false;
        }
    }
    if (run) {
        c.esi = 0x00827ea1u;
        gp4::call_regs(0x0053c8c8, c);
    } else {
        c.eax = 0u;
    }
    *r = c;
}
GP4_IMPL(0x0053283c, FUN_0053283c, "regs(ebx:u32, ecx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=drv_005117d3+script_all_00835846; gfields={0x007c2a48*22/1:u8{=0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0x80,0xc0,0x40}, 0x007ad8b2:u8{0,1,0xff,0xff}, 0x00a562e9:u8{=0}}")
