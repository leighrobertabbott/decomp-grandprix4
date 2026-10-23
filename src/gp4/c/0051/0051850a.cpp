#include <gp4/gp4.h>
#include <gp4/flags.h>

// Sample start tail: `test byte [0x95404c], 0xff` (the sound-off byte); when it is zero eax, ebx, ecx and edx are
// loaded from the sample request block [0x88f6cc] / [0x88f6d8] / [0x88f6d4] / [0x88f6d0] and the sample start
// 0x00518758 runs; the four registers are pushed and popped around it, so only the flags of that routine remain.
// When the byte is nonzero only the flags of the `test` change.
// FUNCTION: GP4 0x0051850a
void __cdecl FUN_0051850a(gp4::Regs* r) {
    const uint32_t off = GP4_GLOBAL(uint8_t, 0x0095404c);
    if (off != 0u) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(off));
        return;
    }
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.eax = GP4_GLOBAL(uint32_t, 0x0088f6cc);
    c.ebx = GP4_GLOBAL(uint32_t, 0x0088f6d8);
    c.ecx = GP4_GLOBAL(uint32_t, 0x0088f6d4);
    c.edx = GP4_GLOBAL(uint32_t, 0x0088f6d0);
    gp4::call_regs(0x00518758, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0051850a, FUN_0051850a, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=full_00518b09+chan_005188f5+chan_00518654+snd_00518758")
