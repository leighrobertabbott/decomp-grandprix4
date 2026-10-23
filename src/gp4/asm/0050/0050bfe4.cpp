#include <gp4/gp4.h>
#include <gp4/flags.h>

// Address of a texture-cache block from a 9-bit tile code: with t = (code & 0x1ff) ^ 0x3f,
// eax = (t & 0x3f) * 0x100 + ((t >> 6) & 3) * 0x40 + (t >> 8) * 0x4000 + [0x0073d250].
// The flags are those of the final addition of the base pointer.
// FUNCTION: GP4 0x0050bfe4
void __cdecl FUN_0050bfe4(gp4::Regs* r) {
    const uint32_t code = (r->eax & 0x1ffu) ^ 0x3fu;
    const uint32_t shifted = code >> 6;
    const uint32_t high = (shifted >> 2) << 14;
    const uint32_t mid = (shifted & 3u) << 6;
    const uint32_t low = (code & 0x3fu) << 8;
    const uint32_t partial = low + mid + high;
    const uint32_t base = GP4_GLOBAL(uint32_t, 0x0073d250);
    r->eax = partial + base;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::add32(partial, base));
}
GP4_IMPL(0x0050bfe4, FUN_0050bfe4, "regs(eax:u32) -> (eax, cf, pf, af, zf, sf, of); globals=fuzz:i32")
