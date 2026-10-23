#include <gp4/gp4.h>
#include <gp4/flags.h>

// Copies bit 8 of two option words: [0x007ad892] takes bit 8 of [0x00866e92] and [0x0066d8b4] takes
// bit 8 of [0x00866e90] (the other bits stay). Then 0x00520190 publishes the new [0x0066d8b4] bit and
// [0x0095404e] becomes 0xff. ax / dx hold the last word computed (ax = the new [0x0066d8b4], dx = its
// old value with bit 8 cleared); the upper halves of eax / edx are untouched. 0x00520190 keeps every
// register, so the flags are the ones it leaves.
// FUNCTION: GP4 0x005240e6
void __cdecl FUN_005240e6(gp4::Regs* r) {
    uint16_t ax = static_cast<uint16_t>(GP4_GLOBAL(uint16_t, 0x00866e92) & 0x100u);
    uint16_t dx = static_cast<uint16_t>(GP4_GLOBAL(uint16_t, 0x007ad892) & 0xfeffu);
    ax = static_cast<uint16_t>(ax | dx);
    GP4_GLOBAL(uint16_t, 0x007ad892) = ax;

    ax = static_cast<uint16_t>(GP4_GLOBAL(uint16_t, 0x00866e90) & 0x100u);
    dx = static_cast<uint16_t>(GP4_GLOBAL(uint16_t, 0x0066d8b4) & 0xfeffu);
    ax = static_cast<uint16_t>(ax | dx);
    GP4_GLOBAL(uint16_t, 0x0066d8b4) = ax;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.eax = (r->eax & 0xffff0000u) | ax;
    c.edx = (r->edx & 0xffff0000u) | dx;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic16(ax));
    gp4::call_regs(0x00520190, c);
    GP4_GLOBAL(uint8_t, 0x0095404e) = 0xffu;

    r->eax = c.eax;
    r->edx = c.edx;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x005240e6, FUN_005240e6, "regs(eax:u32, edx:u32) -> (eax, edx, cf, pf, af, zf, sf, of); globals=fuzz:i32")
