#include <gp4/gp4.h>
#include <gp4/x87.h>
#include <gp4/flags.h>

// Fills the 0x81-entry table at 0x007a8eec with a decibel-style volume curve:
//   entry 0      = -10000 (0xffffd8f0, silence)
//   entry i >= 1 = round(10000 * (log10(i / D) * A + B) / B) - 10000
// with the doubles A = [0x006f2a94], B = [0x006f2ac4], D = [0x006f2acc]. The whole chain stays on the
// x87 stack (80-bit) until the fistp. The scratch dword 0x006f2bf4 ends up holding the last fistp
// result (index 0x80, before the -10000 bias). pushal/popal keep every register; the flags are those
// of the final `cmp ecx, 0x81` (equal: ZF = PF = 1).
// FUNCTION: GP4 0x00518a9a
void __cdecl FUN_00518a9a(gp4::Regs* r) {
    int32_t* table = GP4_ARRAY(int32_t, 0x007a8eec);

    table[0] = static_cast<int32_t>(0xffffd8f0u);
    for (int32_t i = 1; i != 0x81; ++i) {
        gp4::x87::Ext v = gp4::x87::ext_i32(i) / gp4::x87::ext(GP4_GLOBAL(double, 0x006f2acc));
        v = gp4::x87::fyl2x(gp4::x87::ext_lg2(), v);
        v = v * gp4::x87::ext(GP4_GLOBAL(double, 0x006f2a94));
        v = v + gp4::x87::ext(GP4_GLOBAL(double, 0x006f2ac4));
        v = v / gp4::x87::ext(GP4_GLOBAL(double, 0x006f2ac4));
        v = v * gp4::x87::ext_i32(10000);
        const int32_t q = gp4::x87::fistp32(v);
        GP4_GLOBAL(int32_t, 0x006f2bf4) = q;
        table[i] = q + static_cast<int32_t>(0xffffd8f0u);
    }

    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(0x81u, 0x81u));
}
GP4_IMPL(0x00518a9a, FUN_00518a9a, "regs() -> (cf, pf, af, zf, sf, of)")
