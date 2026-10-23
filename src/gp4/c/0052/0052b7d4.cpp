#include <gp4/gp4.h>
#include <gp4/flags.h>

// Key-preset check. 0x0052be64 builds the pressed-key mask in edx from the current preset ([0x007ab544]);
// when the mask is empty the message record at 0x0081da6f is shown with 0x0053c8c8 and the answer 1
// selects preset 2. The mask is rebuilt, a changed selector byte [0x0081d697] resets the counter
// [0x007ab0ec] and is stored to [0x007ab0f1] (al keeps it), then the front-end poll 0x0052b81a runs
// for the mask in edx. Registers and flags thread through the callees.
// FUNCTION: GP4 0x0052b7d4
void __cdecl FUN_0052b7d4(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x0052be64, c);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.edx));
    if (c.edx == 0u) {
        c.esi = 0x0081da6fu;
        gp4::call_regs(0x0053c8c8, c);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 1u));
        if (c.eax == 1u) {
            GP4_GLOBAL(uint8_t, 0x007ab544) = 2u;
        }
    }

    gp4::call_regs(0x0052be64, c);
    const uint8_t selector = GP4_GLOBAL(uint8_t, 0x0081d697);
    c.eax = (c.eax & 0xffffff00u) | selector;
    const uint8_t previous = GP4_GLOBAL(uint8_t, 0x007ab0f1);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(selector, previous));
    if (selector != previous) {
        GP4_GLOBAL(uint32_t, 0x007ab0ec) = 0u;
        GP4_GLOBAL(uint8_t, 0x007ab0f1) = selector;
    }
    gp4::call_regs(0x0052b81a, c);
    *r = c;
}
GP4_IMPL(0x0052b7d4, FUN_0052b7d4, "regs() -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=captions_0052e131+presets_007ab5b4; gfields={0x00a562e9:u8{=0}, 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}, 0x007ab0f1:u8{=0,1,0xff}}; emu=skip:win32 PeekMessageA")
