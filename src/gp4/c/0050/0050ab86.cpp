#include <gp4/gp4.h>

// Two-step angle decomposition of the vector (DAT_009630b4, DAT_009630b8, DAT_009630bc): eax returns the
// 16-bit angle of (b4, bc) (0x00401315); the secondary angle is that of (cosine-or-sine of the folded first
// angle * b8 >> 14, b4 or bc) taken in the half-octant the folded angle falls in, and goes to the low word of
// edx. The flags are those the second 0x00401315 leaves; ecx and the other registers pass through.
// FUNCTION: GP4 0x0050ab86
void __cdecl FUN_0050ab86(gp4::Regs* r) {
    const int32_t x = static_cast<int32_t>(GP4_GLOBAL(uint32_t, 0x009630b4));
    const int32_t y = static_cast<int32_t>(GP4_GLOBAL(uint32_t, 0x009630b8));
    const int32_t z = static_cast<int32_t>(GP4_GLOBAL(uint32_t, 0x009630bc));

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.eax = static_cast<uint32_t>(x);
    c.edx = static_cast<uint32_t>(z);
    gp4::call_regs(0x00401315, c);
    const uint32_t first = c.eax;

    uint16_t angle = static_cast<uint16_t>(first);
    if (static_cast<int16_t>(angle) < 0) {
        angle = static_cast<uint16_t>(0u - angle);
    }
    if (angle >= 0x4000u) {
        angle = static_cast<uint16_t>(0x8000u - angle);
    }

    uint32_t other;
    if (angle < 0x2000u) {
        c.eax = (c.eax & 0xffff0000u) | angle;
        gp4::call_regs(0x0040119c, c);
        other = static_cast<uint32_t>(z);
    } else {
        angle = static_cast<uint16_t>(0x4000u - angle);
        c.eax = (c.eax & 0xffff0000u) | angle;
        gp4::call_regs(0x0040119c, c);
        other = static_cast<uint32_t>(x);
    }
    const uint32_t scaled = static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(c.eax))) * static_cast<uint32_t>(y);
    c.eax = static_cast<uint32_t>(static_cast<int32_t>(scaled) >> 14);
    if (static_cast<int32_t>(other) < 0) {
        other = 0u - other;
    }
    c.edx = other;
    gp4::call_regs(0x00401315, c);
    c.edx = (c.edx & 0xffff0000u) | (c.eax & 0xffffu);
    c.eax = first;
    *r = c;
}
GP4_IMPL(0x0050ab86, FUN_0050ab86,
         "regs() -> (eax, edx, cf, pf, af, zf, sf, of); gfields={0x009630b4:i32[-0x7fffffff..0x7fffffff], 0x009630b8:i32[-0x7fffffff..0x7fffffff], 0x009630bc:i32[-0x7fffffff..0x7fffffff]}")
