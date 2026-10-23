#include <gp4/gp4.h>
#include <gp4/flags.h>

namespace {
// The 22 car records of 0x41c bytes at 0x0066fef0 are walked with a record pointer.
static __declspec(noinline) uint32_t first_car() { return 0x0066fef0u; }

// (a * b) >> 14 on the signed 64-bit product, low 32 bits kept (imul / shrd eax, edx, 14).
static inline int32_t q14_scale(int32_t a, int32_t b) {
    return static_cast<int32_t>(static_cast<uint32_t>((static_cast<int64_t>(a) * b) >> 14));
}
}  // namespace

// pushal wrapper that searches the view scale [0x006f3bac]. Starting from [0x00875278] it counts, for up to
// [0x006f3bc0] rounds (ending earlier on the conditions below), the cars whose state bit +0x7a & 0x80 is clear
// and which lie in range: the car position (>> 5, relative to the view origin [0x007a8dd4] / [0x007a8ddc]) goes
// through the Q14 matrix routine 0x0051e502; a negative [0x008754f0] counts as behind ([0x006f3bc8]), a depth
// not above |[0x008754e8]| as outside ([0x006f3bcc]), otherwise the depth * 32 divided by the scale is compared
// with the window [0x00876ef0, 0x007f9af8) and counted in [0x006f3bd0]. When the count equals the target
// [0x006f3bd4] the search ends; too few cars in range scale the value up by [0x006f3bb0] (capped at 0x1f00), too
// many scale it down by [0x006f3bb4] (floored at 0x80); five rounds at the cap/floor also end it. The result
// goes to [0x009e1754], [0x006f3ba0] and [0x006f3bbc]. popal restores every register and leaves the flags of the
// last compare/dec.
// FUNCTION: GP4 0x00551b64
void __cdecl FUN_00551b64(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint32_t start = GP4_GLOBAL(uint32_t, 0x00875278);
    GP4_GLOBAL(uint32_t, 0x006f3bb8) = start;
    GP4_GLOBAL(uint32_t, 0x006f3bac) = start;
    GP4_GLOBAL(uint32_t, 0x006f3bc4) = 0u;
    uint32_t rounds = GP4_GLOBAL(uint32_t, 0x006f3bc0);
    uint32_t flags = r->eflags;

    for (;;) {
        GP4_GLOBAL(uint32_t, 0x006f3bc8) = 0u;
        GP4_GLOBAL(uint32_t, 0x006f3bcc) = 0u;
        GP4_GLOBAL(uint32_t, 0x006f3bd0) = 0u;
        uint32_t car = first_car();
        for (uint32_t left = 0x16u; left != 0u; --left, car += 0x41cu) {
            if ((GP4_FIELD(uint8_t, car, 0x7a) & 0x80u) != 0u) {
                continue;
            }
            GP4_GLOBAL(int32_t, 0x00934df0) = (GP4_FIELD(int32_t, car, 0) >> 5) - GP4_GLOBAL(int32_t, 0x007a8dd4);
            GP4_GLOBAL(int32_t, 0x00934df4) = (GP4_FIELD(int32_t, car, 4) >> 5) - GP4_GLOBAL(int32_t, 0x007a8ddc);
            c.ecx = 0u;
            gp4::call_regs(0x0051e502, c);

            const int32_t depth = GP4_GLOBAL(int32_t, 0x008754f0);
            if (depth < 0) {
                GP4_GLOBAL(uint32_t, 0x006f3bc8) += 1u;
                continue;
            }
            int32_t lateral = GP4_GLOBAL(int32_t, 0x008754e8);
            if (lateral < 0) {
                lateral = static_cast<int32_t>(0u - static_cast<uint32_t>(lateral));
            }
            if (lateral >= depth) {
                GP4_GLOBAL(uint32_t, 0x006f3bcc) += 1u;
                continue;
            }
            const int32_t scaled = depth >> 3;
            if (scaled > 0x19000) {
                continue;
            }
            const int32_t divisor = GP4_GLOBAL(int32_t, 0x006f3bac);
            const int64_t dividend = static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(scaled) << 2)) << 6;
            int32_t remainder;
            const int32_t distance = gp4::idiv64(dividend, divisor, &remainder);
            if (distance < GP4_GLOBAL(int32_t, 0x00876ef0)) {
                continue;
            }
            if (distance >= GP4_GLOBAL(int32_t, 0x007f9af8)) {
                continue;
            }
            GP4_GLOBAL(uint32_t, 0x006f3bd0) += 1u;
        }

        GP4_GLOBAL(uint32_t, 0x006f3bc4) += 1u;
        const int32_t counted = GP4_GLOBAL(int32_t, 0x006f3bd0);
        const int32_t wanted = GP4_GLOBAL(int32_t, 0x006f3bd4);
        flags = gp4::flags::sub32(static_cast<uint32_t>(counted), static_cast<uint32_t>(wanted));
        bool again;
        if (counted > wanted) {
            // too many cars in range: shrink the scale towards 0x80
            int32_t value = q14_scale(GP4_GLOBAL(int32_t, 0x006f3bac), GP4_GLOBAL(int32_t, 0x006f3bb4));
            flags = gp4::flags::sub32(static_cast<uint32_t>(value), 0x80u);
            if (value < 0x80) {
                value = 0x80;
            }
            GP4_GLOBAL(int32_t, 0x006f3bac) = value;
            flags = gp4::flags::sub32(static_cast<uint32_t>(value), 0x80u);
            again = true;
            if (value <= 0x80) {
                const int32_t passes = GP4_GLOBAL(int32_t, 0x006f3bc4);
                flags = gp4::flags::sub32(static_cast<uint32_t>(passes), 5u);
                if (passes >= 5) {
                    again = false;
                }
            }
        } else if (counted == wanted) {
            again = false;
        } else {
            // too few cars in range: grow the scale towards 0x1f00
            int32_t value = q14_scale(GP4_GLOBAL(int32_t, 0x006f3bac), GP4_GLOBAL(int32_t, 0x006f3bb0));
            flags = gp4::flags::sub32(static_cast<uint32_t>(value), 0x1f00u);
            if (value > 0x1f00) {
                value = 0x1f00;
            }
            GP4_GLOBAL(int32_t, 0x006f3bac) = value;
            flags = gp4::flags::sub32(static_cast<uint32_t>(value), 0x1f00u);
            again = true;
            if (value >= 0x1f00) {
                const int32_t passes = GP4_GLOBAL(int32_t, 0x006f3bc4);
                flags = gp4::flags::sub32(static_cast<uint32_t>(passes), 5u);
                if (passes >= 5) {
                    again = false;
                }
            }
        }
        if (!again) {
            break;
        }
        flags = gp4::flags::dec32(rounds, flags);
        --rounds;
        if (rounds == 0u) {
            break;
        }
    }

    const uint32_t result = GP4_GLOBAL(uint32_t, 0x006f3bac);
    GP4_GLOBAL(uint32_t, 0x009e1754) = result;
    GP4_GLOBAL(uint32_t, 0x006f3ba0) = result;
    GP4_GLOBAL(uint32_t, 0x006f3bbc) = result;
    r->eflags = gp4::flags::merge(r->eflags, flags);
}
GP4_IMPL(0x00551b64, FUN_00551b64, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x00875278:i32{=0x80,0x100,0x400,0x1f00}, 0x006f3bc0:u32[1..6], 0x006f3bd4:u32[0..22], 0x006f3bb0:i32{=0x4400,0x5000,0x8000}, 0x006f3bb4:i32{=0x3000,0x3c00,0x2000}, 0x0066fef0*22/0x41c:i32[-0x1000000..0x1000000], 0x0066fef4*22/0x41c:i32[-0x1000000..0x1000000], 0x00875294*9/4:i32{=0,0,0x4000,0x2000,-0x2000,0x1000}, 0x00875240:i32{=0,0x4000,-0x4000}, 0x007a8dd4:i32[-0x1000..0x1000], 0x007a8ddc:i32[-0x1000..0x1000], 0x0066ff6a*22/0x41c:u8{=0,0x80,0x7f,0xff}, 0x00876ef0:i32[-1000..1000], 0x007f9af8:i32[0..200000]}")
