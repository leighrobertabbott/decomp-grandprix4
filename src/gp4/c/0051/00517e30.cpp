#include <gp4/gp4.h>
#include <gp4/flags.h>

// Overlay refresh gate: when the byte [0x007aafd4] is zero, [0x007c2e72] is not 0xff and one of the
// bytes [0x00679b4e] / [0x00852d8c] is nonzero, the 2-D overlay elements are redrawn by 0x005178bc and
// 0x00517ab9 and [0x006f3b7c] becomes 0xff. No register changes (the callees are pushal/popal
// routines); the flags are those of the last test or compare on the skipped paths and those the
// callee leaves after the redraw.
// FUNCTION: GP4 0x00517e30
void __cdecl FUN_00517e30(gp4::Regs* r) {
    const uint8_t blocked = GP4_GLOBAL(uint8_t, 0x007aafd4);
    uint32_t arith = gp4::flags::logic8(blocked);
    if (blocked == 0u) {
        const uint8_t mode = GP4_GLOBAL(uint8_t, 0x007c2e72);
        arith = gp4::flags::sub8(mode, 0xffu);
        if (mode != 0xffu) {
            uint8_t gate = GP4_GLOBAL(uint8_t, 0x00679b4e);
            arith = gp4::flags::logic8(gate);
            if (gate == 0u) {
                gate = GP4_GLOBAL(uint8_t, 0x00852d8c);
                arith = gp4::flags::logic8(gate);
            }
            if (gate != 0u) {
                gp4::Regs c = *r;
                c.st_in = 0;
                c.st_out = 0;
                c.st_xin_mask = 0;
                c.st_xout_mask = 0;
                c.eflags = gp4::flags::merge(c.eflags, arith);
                gp4::call_regs(0x005178bc, c);
                gp4::call_regs(0x00517ab9, c);
                GP4_GLOBAL(uint8_t, 0x006f3b7c) = 0xffu;
                *r = c;
                return;
            }
        }
    }
    r->eflags = gp4::flags::merge(r->eflags, arith);
}
GP4_IMPL(0x00517e30, FUN_00517e30, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=gfx_0051d1df; gfields={0x007a8e18:ptr[0x400]:bytes, 0x006975c4:u32[0..0x40], 0x00679b3c:i32[0..3], 0x00679b2c:i32[0..3], 0x00679ba4:i32[0..3], 0x007aafd4:u8{=0,0,1}, 0x007c2e72:u8{=0,0xff,1}, 0x00679b4e:u8{=0,1}, 0x00852d8c:u8{=0,1}}")
