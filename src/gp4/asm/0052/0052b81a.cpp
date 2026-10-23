#include <gp4/gp4.h>
#include <gp4/flags.h>

// Runs the front-end poll for the button mask edx (pushal/popal wrapper). The mask is stored at 0x00828164
// and 0x007a93c8 is set to 0xfff; a zero mask leaves only the flags of `or edx, edx`. Otherwise the empty
// routine 0x00527f80 (eax = 0x2d7) and the table filler 0x00534a9a run inside their own pushal/popal, then
// the counters 0x007ab0ec, 0x007a9798 and the dword 0x00828293 are cleared and the byte 0x00828168 set to
// 0xff around the poll: with [0x007ab0f1] == 0xff by 0x00534bbb alone, else by 0x00534b79 then 0x00534b9a.
// The byte 0x00828168 is cleared again. Every register is restored; the flags are those the last callee (or
// the `or edx, edx`) leaves.
// FUNCTION: GP4 0x0052b81a
void __cdecl FUN_0052b81a(gp4::Regs* r) {
    const uint32_t mask = r->edx;
    GP4_GLOBAL(uint32_t, 0x00828164) = mask;
    GP4_GLOBAL(uint32_t, 0x007a93c8) = 0xfffu;
    const uint32_t maskFlags = gp4::flags::logic32(mask);
    if (mask == 0u) {
        r->eflags = gp4::flags::merge(r->eflags, maskFlags);
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.eflags = gp4::flags::merge(c.eflags, maskFlags);

    gp4::Regs t = c;
    t.eax = 0x2d7u;
    gp4::call_regs(0x00527f80, t);
    gp4::call_regs(0x00534a9a, t);
    c.eflags = t.eflags;

    const uint32_t selector = GP4_GLOBAL(uint8_t, 0x007ab0f1);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(selector, 0xffu));
    GP4_GLOBAL(uint32_t, 0x007ab0ec) = 0u;
    GP4_GLOBAL(uint32_t, 0x007a9798) = 0u;
    GP4_GLOBAL(uint32_t, 0x00828293) = 0u;
    GP4_GLOBAL(uint8_t, 0x00828168) = 0xffu;
    if (selector == 0xffu) {
        gp4::call_regs(0x00534bbb, c);
    } else {
        gp4::call_regs(0x00534b79, c);
        gp4::call_regs(0x00534b9a, c);
    }
    GP4_GLOBAL(uint8_t, 0x00828168) = 0u;

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0052b81a, FUN_0052b81a, "regs(edx:u32{=0,0x1000,0x2000,0x40}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=tab_00835846; gfields={0x007ab0f1:u8{=0,1,0xff}}; emu=skip:win32 PeekMessageA")
