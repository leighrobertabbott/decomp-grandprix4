#include <gp4/gp4.h>
#include <gp4/flags.h>

// Flags of the two-operand `imul r32, m32` (oracle model): CF = OF = the 64-bit product does not
// fit the low dword, PF/ZF/SF come from the low dword, AF = 0.
static inline uint32_t imulFlags32(int64_t product) {
    const uint32_t low = static_cast<uint32_t>(product);
    const bool overflow = product != static_cast<int64_t>(static_cast<int32_t>(low));
    return (overflow ? (gp4::flags::CF | gp4::flags::OF) : 0u) | gp4::flags::szp(low, 32);
}

// Stores (value * [0x00b1bf40]) / 0x50 (signed 32-bit product, idiv by 0x50) at 0x00831560, then runs
// the no-op hook 0x0054633d. The original saves and restores eax, ebx and edx around the body, so
// every register is unchanged; the idiv leaves the flags of the preceding `imul eax, [0xb1bf40]`
// and the hook and the pops keep them.
// FUNCTION: GP4 0x005462cb
void __cdecl FUN_005462cb(gp4::Regs* r, int32_t arg0) {
    const int32_t pitch = GP4_GLOBAL(int32_t, 0x00b1bf40);
    const int32_t scaled = static_cast<int32_t>(static_cast<uint32_t>(arg0) * static_cast<uint32_t>(pitch));
    GP4_GLOBAL(int32_t, 0x00831560) = scaled / 0x50;
    r->eflags = gp4::flags::merge(r->eflags,
        imulFlags32(static_cast<int64_t>(arg0) * static_cast<int64_t>(pitch)));

    gp4::call_regs(0x0054633d, *r);
}
GP4_IMPL(0x005462cb, FUN_005462cb, "regs(eax:u32, ebx:u32, edx:u32, arg0:i32) -> (cf, pf, af, zf, sf, of); pop=4; globals=fuzz:i32")
