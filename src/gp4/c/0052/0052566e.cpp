#include <gp4/gp4.h>
#include <gp4/flags.h>

// Decides, in CF, whether a step of the ring at [0x006f3ae4] has reached its mark. CF clear (clc) when
// the position is still below the limit, set (stc) otherwise; the other flags and eax/edx are those of
// the last instruction run before the clc/stc.
//   [0x006f3ae0] >= 0:  CF = ([0x006f3ae4] >= [0x006f399c]).
//   [0x006f3ae0] <  0:  CF = 0 when [0x006f3ae4] < [0x006f3990]; CF = 1 when the bytes
//     [0x006f3c03] == 0xff, [0x006f3c01] != 0xff or [0x006f3c00] == 0xff, or the distance
//     [0x006f3ae4] - max([0x006f3990], 8) >= [0x006f3b90]. Otherwise the 16-bit difference of the word
//     the pointer chain [[0x00679d30] + 0x1c] addresses from [0x00679b5c] - 0x8000 is taken as an
//     absolute value: below [0x006f3bfc] it sets [0x006f3c00] = 0xff and [0x006f3b88] =
//     [0x0066d814] + [0x006f3b8c], else it clears [0x006f3c01]; CF = 1 either way.
// FUNCTION: GP4 0x0052566e
void __cdecl FUN_0052566e(gp4::Regs* r) {
    const int32_t sign = GP4_GLOBAL(int32_t, 0x006f3ae0);
    uint32_t fl = gp4::flags::logic32(static_cast<uint32_t>(sign));
    uint32_t carry = 1u;

    if (sign >= 0) {
        r->eax = GP4_GLOBAL(uint32_t, 0x006f3ae4);
        const uint32_t limit = GP4_GLOBAL(uint32_t, 0x006f399c);
        fl = gp4::flags::sub32(r->eax, limit);
        if (static_cast<int32_t>(r->eax) < static_cast<int32_t>(limit)) carry = 0u;
    } else {
        r->eax = GP4_GLOBAL(uint32_t, 0x006f3ae4);
        const uint32_t floorPos = GP4_GLOBAL(uint32_t, 0x006f3990);
        fl = gp4::flags::sub32(r->eax, floorPos);
        if (static_cast<int32_t>(r->eax) < static_cast<int32_t>(floorPos)) {
            carry = 0u;
        } else {
            const uint8_t b3 = GP4_GLOBAL(uint8_t, 0x006f3c03);
            fl = gp4::flags::sub8(b3, 0xffu);
            if (b3 != 0xffu) {
                const uint8_t b1 = GP4_GLOBAL(uint8_t, 0x006f3c01);
                fl = gp4::flags::sub8(b1, 0xffu);
                if (b1 == 0xffu) {
                    const uint8_t b0 = GP4_GLOBAL(uint8_t, 0x006f3c00);
                    fl = gp4::flags::sub8(b0, 0xffu);
                    if (b0 != 0xffu) {
                        r->edx = GP4_GLOBAL(uint32_t, 0x006f3990);
                        fl = gp4::flags::sub32(r->edx, 8u);
                        if (static_cast<int32_t>(r->edx) < 8) r->edx = 8u;
                        const uint32_t before = r->eax;
                        r->eax = before - r->edx;
                        fl = gp4::flags::sub32(before, r->edx);
                        const uint32_t gap = GP4_GLOBAL(uint32_t, 0x006f3b90);
                        fl = gp4::flags::sub32(r->eax, gap);
                        if (static_cast<int32_t>(r->eax) < static_cast<int32_t>(gap)) {
                            const uint32_t chain = GP4_FIELD(uint32_t, GP4_GLOBAL(uint32_t, 0x00679d30), 0x1c);
                            uint32_t ax = GP4_FIELD(uint16_t, chain, 0);
                            r->eax = (chain & 0xffff0000u) | ax;
                            const uint32_t m = GP4_GLOBAL(uint16_t, 0x00679b5c);
                            fl = gp4::flags::sub16(ax, m);
                            ax = (ax - m) & 0xffffu;
                            fl = gp4::flags::sub16(ax, 0x8000u);
                            ax = (ax - 0x8000u) & 0xffffu;
                            fl = gp4::flags::logic16(ax);
                            if ((ax & 0x8000u) != 0u) {
                                fl = gp4::flags::neg16(ax);
                                ax = (0u - ax) & 0xffffu;
                            }
                            r->eax = (r->eax & 0xffff0000u) | ax;
                            const uint32_t tolerance = GP4_GLOBAL(uint16_t, 0x006f3bfc);
                            fl = gp4::flags::sub16(ax, tolerance);
                            if (static_cast<int16_t>(ax) < static_cast<int16_t>(tolerance)) {
                                GP4_GLOBAL(uint8_t, 0x006f3c00) = 0xffu;
                                r->eax = GP4_GLOBAL(uint32_t, 0x006f3b8c);
                                const uint32_t base = GP4_GLOBAL(uint32_t, 0x0066d814);
                                GP4_GLOBAL(uint32_t, 0x006f3b88) = base + r->eax;
                                fl = gp4::flags::add32(base, r->eax);
                            } else {
                                GP4_GLOBAL(uint8_t, 0x006f3c01) = 0u;
                            }
                        }
                    }
                }
            }
        }
    }
    r->eflags = gp4::flags::merge(r->eflags, (fl & ~1u) | carry);
}
GP4_IMPL(0x0052566e, FUN_0052566e, "regs() -> (eax, edx, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x006f3ae0:i32{=-1,0,1,-5}, 0x006f3ae4:i32{=0,4,8,12,20,30}, 0x006f3990:i32{=0,4,8,12,20}, 0x006f399c:i32{=0,4,8,12,20,30}, 0x006f3b90:i32{=0,3,8,15,40}, 0x006f3c00:u8{=0,0xff}, 0x006f3c01:u8{=0,0xff,0xff}, 0x006f3c03:u8{=0,0xff}, 0x00679b5c:u16{=0,1,0xffff,2}, 0x006f3bfc:u16{=0,1,3,4,0x100,0x200}, 0x00679d30:ptr[0x40]:{0x1c:ptr[8]:{0:u16{=0x8000,0x8003,0x7ffd,0x8100,0}}}}")
