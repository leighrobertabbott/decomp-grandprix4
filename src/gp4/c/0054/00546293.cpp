#include <gp4/gp4.h>
#include <gp4/flags.h>

// Flags of the two-operand `imul r32, m32` (oracle model): CF = OF = the 64-bit product does not
// fit the low dword, PF/ZF/SF come from the low dword, AF = 0.
static inline uint32_t imulFlags32(int64_t product) {
    const uint32_t low = static_cast<uint32_t>(product);
    const bool overflow = product != static_cast<int64_t>(static_cast<int32_t>(low));
    return (overflow ? (gp4::flags::CF | gp4::flags::OF) : 0u) | gp4::flags::szp(low, 32);
}

// Converts a (column, row)-style pair of coordinates to device units: the first scaled by
// [0xb1bf40] / 0x50 into 0x831560, the second scaled by [0xb1bf80] into 0x831564, then runs the
// no-op hook 0x54633d (which keeps every register and flag). eax, ebx and edx are saved and
// restored; the flags left behind are those of the second `imul`.
// FUNCTION: GP4 0x00546293
void __cdecl FUN_00546293(gp4::Regs* r, int32_t arg0, int32_t arg1) {
    const int32_t pitch = GP4_GLOBAL(int32_t, 0x00b1bf40);
    const int32_t scaled = static_cast<int32_t>(static_cast<uint32_t>(arg0) * static_cast<uint32_t>(pitch));
    GP4_GLOBAL(int32_t, 0x00831560) = scaled / 0x50;

    const int32_t scaleY = GP4_GLOBAL(int32_t, 0x00b1bf80);
    GP4_GLOBAL(uint32_t, 0x00831564) = static_cast<uint32_t>(arg1) * static_cast<uint32_t>(scaleY);
    r->eflags = gp4::flags::merge(r->eflags,
        imulFlags32(static_cast<int64_t>(arg1) * static_cast<int64_t>(scaleY)));

    gp4::call_regs(0x0054633d, *r);
}
GP4_IMPL(0x00546293, FUN_00546293, "regs(eax:u32, ebx:u32, edx:u32, arg0:i32, arg1:i32) -> (cf, pf, af, zf, sf, of); pop=8; globals=fuzz:i32")
