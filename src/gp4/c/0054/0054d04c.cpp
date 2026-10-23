#include <gp4/gp4.h>
#include <gp4/flags.h>

// Fills the string-pointer table entries 0xbc8..0xbcf (dwords at 0x835846 + 4 * 0xbc8) for the printer
// list: min(count, 8) entries point at consecutive zero-terminated byte-code strings of the stream at
// 0x831584 (count = [0x0083157c]; the skipper 0x0054d0b9 steps esi past one entry per call), the
// remaining 8 - count entries point at the empty string 0x835807. `pushal ... popal` restores every
// register; the flags are those of the final `or ecx, ecx` of the second loop (ecx = 0), i.e. a
// logic result of zero (ZF = PF = 1). The `cmp ecx, 0 ; jae` clamp after `8 - count` can never
// fire, so a count above 8 would run the pad loop 2^32 - (count - 8) times.
// FUNCTION: GP4 0x0054d04c
void __cdecl FUN_0054d04c(gp4::Regs* r) {
    const uint32_t count = GP4_GLOBAL(uint32_t, 0x0083157c);
    uint32_t slot = 0x00835846u + (0xbc8u << 2);
    uint32_t stream = 0x00831584u;
    uint32_t n = count;
    if (n > 8u) {
        n = 8u;
    }
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    while (n != 0u) {
        GP4_GLOBAL(uint32_t, slot) = stream;
        slot += 4u;
        c.esi = stream;
        c.edi = slot;
        c.ecx = n;
        gp4::call_regs(0x0054d0b9, c);
        stream = c.esi;
        --n;
    }
    uint32_t pad = 8u - count;
    while (pad != 0u) {
        GP4_GLOBAL(uint32_t, slot) = 0x00835807u;
        slot += 4u;
        --pad;
    }
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic32(0u));
}
GP4_IMPL(0x0054d04c, FUN_0054d04c, "regs() -> (cf, pf, af, zf, sf, of); gfields={0x0083157c:u32[0..8], 0x00831584*512/1:u8{=0,0,0x14,0x20,0x41,0xff}}")
