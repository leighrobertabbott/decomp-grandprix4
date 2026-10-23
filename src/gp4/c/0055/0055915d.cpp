#include <gp4/gp4.h>
#include <gp4/flags.h>

// Camera angle record reader: esi points at a pair of words (yaw, pitch). When the byte 0x0086857c is 1 the pair is
// copied to 0x008911f6 / 0x008911f8 (ax carries the last word) and the rotation table rebuild 0x00553f31 runs
// (it also leaves the yaw/pitch words in ax/dx and the 1/cos helper's ebp). In both cases esi advances by 4 and
// the flags are those of that `add esi, 4`.
// FUNCTION: GP4 0x0055915d
void __cdecl FUN_0055915d(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    if (GP4_GLOBAL(uint8_t, 0x0086857c) == 1u) {
        const uint16_t yaw = GP4_FIELD(uint16_t, c.esi, 0);
        GP4_GLOBAL(uint16_t, 0x008911f6) = yaw;
        const uint16_t pitch = GP4_FIELD(uint16_t, c.esi, 2);
        c.eax = (c.eax & 0xffff0000u) | pitch;
        GP4_GLOBAL(uint16_t, 0x008911f8) = pitch;
        gp4::call_regs(0x00553f31, c);
    }
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.esi, 4u));
    c.esi += 4u;
    *r = c;
}
GP4_IMPL(0x0055915d, FUN_0055915d, "regs(eax:u32, edx:u32, ebp:u32, esi:ptr[0x10]:{0:u16{=0,0x4000,0x8000,0x1234}, 2:u16{=0x10,0x123,0x3ffc,0x4000}}) -> (eax, edx, ebp, esi, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x0086857c:u8{=0,1}, 0x008911fe:u16{=0,0x4000,0x8000,0x1234}, 0x00891200:u16{=0x10,0x123,0x3ffc,0x4000}}")
