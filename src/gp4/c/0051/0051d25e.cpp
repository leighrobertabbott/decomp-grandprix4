#include <gp4/gp4.h>
#include <gp4/flags.h>

// Byte-identical twin of 0x0051d1d0 (2-D overlay element draw gate) in front of the pushal thunk
// 0x0051d26d: when the mode byte [0x007ad844] is 0xff the thunk draws the element (group ebp, record
// edx, element record ebx, frame eax) and popal restores every register, so only the flags survive:
// those of `cmp byte [0x7ad844], 0xff` when the gate is closed, otherwise the thunk's last flag writer.
// FUNCTION: GP4 0x0051d25e
void __cdecl FUN_0051d25e(gp4::Regs* r) {
    const uint8_t mode = GP4_GLOBAL(uint8_t, 0x007ad844);
    if (mode == 0xffu) {
        gp4::Regs c = *r;
        c.st_in = 0;
        c.st_out = 0;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
        gp4::call_regs(0x0051d26d, c);
        r->eflags = gp4::flags::merge(r->eflags, c.eflags);
        return;
    }
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(mode, 0xffu));
}
GP4_IMPL(0x0051d25e, FUN_0051d25e, "regs(eax:u32[0..15], ebx:u32[0..40], edx:u32[0..4], ebp:u32[0..34]) -> (cf, pf, af, zf, sf, of); globals=layout=gfx_0051d1df")
