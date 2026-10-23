#include <gp4/gp4.h>
#include <gp4/flags.h>

// Hand-written helper of the renderer: maps the low five bits of eax to an offset into the block that
// starts at the pointer 0x0073d254. With a = (eax & 0x1f) ^ 7 the offset is (a & 7) * 0x400 +
// ((a >> 3) & 1) * 0x80 + (a >> 4) * 0x2000; eax = offset + [0x0073d254] with the flags of that final add.
// FUNCTION: GP4 0x0050bf6f
void __cdecl FUN_0050bf6f(gp4::Regs* r) {
    const uint32_t a = (r->eax & 0x1fu) ^ 7u;
    const uint32_t high = a >> 3;
    const uint32_t offset = (((a & 7u) << 10) + ((high & 1u) << 7)) + ((high >> 1) << 13);
    const uint32_t base = GP4_GLOBAL(uint32_t, 0x0073d254);
    r->eax = offset + base;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::add32(offset, base));
}
GP4_IMPL(0x0050bf6f, FUN_0050bf6f, "regs(eax:u32) -> (eax, cf, pf, af, zf, sf, of); globals=fuzz:i32")
