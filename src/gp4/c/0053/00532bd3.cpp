#include <gp4/gp4.h>
#include <gp4/flags.h>

// Input-state refresh: when the mode byte [0x007aafd3] is 0xff the poll 0x0054a268 runs, then al is
// the byte [0x00824566] (or-ed with [0x00824567] while the mode is still 0xff). A non-zero result sets the
// byte [0x007a93e6] to 0xff. The final `cmp al, 0; jne` is always taken (al was just tested non-zero), so
// the store of 0x17 into [0x00824566] after it can never run. One register block is threaded through the
// callee; the flags are those of the last flag writer.
// FUNCTION: GP4 0x00532bd3
void __cdecl FUN_00532bd3(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint8_t mode = GP4_GLOBAL(uint8_t, 0x007aafd3);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
    if (mode < 0xffu) {
        *r = c;
        return;
    }
    gp4::call_regs(0x0054a268, c);

    uint32_t al = GP4_GLOBAL(uint8_t, 0x00824566);
    const uint8_t mode2 = GP4_GLOBAL(uint8_t, 0x007aafd3);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode2, 0xffu));
    if (mode2 == 0xffu) {
        al |= GP4_GLOBAL(uint8_t, 0x00824567);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(al));
    }
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(al));
    c.eax = (c.eax & 0xffffff00u) | al;
    if (al != 0u) {
        GP4_GLOBAL(uint8_t, 0x007a93e6) = 0xffu;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(al, 0u));
    }
    *r = c;
}
GP4_IMPL(0x00532bd3, FUN_00532bd3, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=mode_007aafd3; gfields={0x007aafd3:u8{=0xff,0xff,0xff,0xff,0x10}, 0x00b1c8c8:u32{=1,2}, 0x00824566:u8{=0,0,1,2,0x17}, 0x00824567:u8{=0,0,1,2}}; emu=skip:win32 PeekMessageA")
