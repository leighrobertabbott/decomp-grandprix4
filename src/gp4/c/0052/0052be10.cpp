#include <gp4/gp4.h>
#include <gp4/flags.h>

// Waits for a key-binding change screen. Does nothing while the byte [0x008270ca] is set. Otherwise
// 0x0052be64 loads the key preset and builds the mask edx of bound keys; when none of the current key bits
// [0x007ab0ec] that differ from the mask and are in it (within 0xfff) are left the routine returns. Else the
// poll 0x0053c8c8 runs with esi = 0x0081da5b: a result of 1 clears the preset index [0x007ab544] and runs
// 0x0052b942, 0x0052b96d and 0x0052e131 (eax = 0 on entry); any other result reloads the preset
// (0x0052be64), runs 0x0052b81a and tests again. Registers and flags come back as the last callee or
// test leaves them.
// FUNCTION: GP4 0x0052be10
void __cdecl FUN_0052be10(gp4::Regs* r) {
    const uint8_t blocked = GP4_GLOBAL(uint8_t, 0x008270ca);
    const uint32_t arith = gp4::flags::sub8(blocked, 0u);
    if (blocked != 0u) {
        r->eflags = gp4::flags::merge(r->eflags, arith);
        return;
    }
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.eflags = gp4::flags::merge(c.eflags, arith);

    for (;;) {
        gp4::call_regs(0x0052be64, c);
        c.eax = GP4_GLOBAL(uint32_t, 0x007ab0ec);
        c.eax ^= c.edx;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
        c.eax &= c.edx;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
        c.eax &= 0xfffu;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
        if (c.eax == 0u) {
            *r = c;
            return;
        }
        c.esi = 0x0081da5bu;
        gp4::call_regs(0x0053c8c8, c);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(c.eax & 0xffu, 1u));
        if ((c.eax & 0xffu) == 1u) {
            c.eax = 0u;
            GP4_GLOBAL(uint8_t, 0x007ab544) = 0u;
            gp4::call_regs(0x0052b942, c);
            gp4::call_regs(0x0052b96d, c);
            gp4::call_regs(0x0052e131, c);
            *r = c;
            return;
        }
        gp4::call_regs(0x0052be64, c);
        gp4::call_regs(0x0052b81a, c);
    }
}
GP4_IMPL(0x0052be10, FUN_0052be10, "regs(edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=captions_0052e131+presets_007ab5b4+case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70+tab_00835846; gfields={0x008270ca:u8{=0,0,1}, 0x007ab0f1:u8{=0,1,0xff}, 0x00a562e9:u8{=0,1}, 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920, 0x00b2cefc:u32{=0,1}, 0x00b2cf04:u32{=0,0x1234}}; emu=skip:win32 PeekMessageA")
