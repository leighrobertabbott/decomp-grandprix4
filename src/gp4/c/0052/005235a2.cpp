#include <gp4/gp4.h>
#include <gp4/flags.h>

// Per-frame refresh of the overlay/input state: runs 0x005141fd, 0x00517d80, 0x00517e30, 0x00517e66 and
// 0x00516c2b in turn, then 0x00517800 when the byte [0x00852d8c] is set and 0x00516bb2 when the byte
// [0x007aafd4] is set. One register block is threaded through the callees; the flags are those of the
// last byte test or of the last callee that ran.
// FUNCTION: GP4 0x005235a2
void __cdecl FUN_005235a2(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x005141fd, c);
    gp4::call_regs(0x00517d80, c);
    gp4::call_regs(0x00517e30, c);
    gp4::call_regs(0x00517e66, c);
    gp4::call_regs(0x00516c2b, c);
    const uint8_t a = GP4_GLOBAL(uint8_t, 0x00852d8c);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(a));
    if (a != 0u) {
        gp4::call_regs(0x00517800, c);
    }
    const uint8_t b = GP4_GLOBAL(uint8_t, 0x007aafd4);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(b));
    if (b != 0u) {
        gp4::call_regs(0x00516bb2, c);
    }
    *r = c;
}
GP4_IMPL(0x005235a2, FUN_005235a2, "regs(eax:u32, ecx:u32) -> (eax, ecx, esi, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=ptr_00679d30+keys_008245a0+clock_0066d814+gfx_0051d1df; gfields={0x0066d7a4:u8{=0,0xff}, 0x0066d844:u32{=0,1,5}, 0x0066d854:u32{=0,1}, 0x0066d848:u32{=0,1,100}, 0x00679b4e:u8{=0,1}, 0x007aafd4:u8{=0,0,1}, 0x007c2e72:u8{=0,0xff,1}, 0x00852d8c:u8{=0,1}, 0x007a8e18:ptr[0x400]:bytes, 0x006975c4:u32[0..0x40], 0x00679b3c:i32[0..3], 0x00679b2c:i32[0..3], 0x00679ba4:i32[0..3], 0x0088ff45:u8{=0,0xff,1}, 0x007ad88e:u8{=0,0x80,0xff}, 0x0088ff40:u32{0,1,100,5000,0x8000,0xffff0000}}")
