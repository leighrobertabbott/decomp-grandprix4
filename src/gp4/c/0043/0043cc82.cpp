#include <gp4/gp4.h>
#include <gp4/flags.h>

// Classifies the next byte of the shift-register generator at 0x00401462: below 0x80 gives 0,
// below 0xc0 gives -1, otherwise 1. Its only caller (0x0043cd92) keeps its loop counter in ecx across
// the call, so this is written in the registers convention: the other registers pass through, eax
// holds the class and the flags are those of the last compare.
// FUNCTION: GP4 0x0043cc82
void __cdecl FUN_0043cc82(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x00401462, c);
    const uint32_t value = c.eax & 0xffu;
    uint32_t flags;
    if (value < 0x80u) {
        flags = gp4::flags::sub32(value, 0x80u);
        c.eax = 0;
    } else if (value < 0xc0u) {
        flags = gp4::flags::sub32(value, 0xc0u);
        c.eax = 0xffffffffu;
    } else {
        flags = gp4::flags::sub32(value, 0xc0u);
        c.eax = 1;
    }
    c.eflags = gp4::flags::merge(c.eflags, flags);
    *r = c;
}
GP4_IMPL(0x0043cc82, FUN_0043cc82, "regs() -> (eax, cf, pf, af, zf, sf, of); globals=layout=state_0066d8c0")
