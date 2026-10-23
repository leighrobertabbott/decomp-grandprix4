#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws the digits of a packed time value [0x0066d860] (below 0x959000, signed) into the readout, one
// glyph at a time through 0x0051f3bd (al = the character): selector [0x0088fe14] = 4, the cursor
// bytes 0x0088fd94..97 cleared, the dword copied to 0x0088fde0, then the high nibble of its byte +2
// ('0' + n; the whole eax is also stored at 0x008660dc), the low nibble of that byte (stored at
// 0x008660e0, cursor byte 0x0088fd96 advanced by 5 between the two glyphs) and the high nibble of byte
// +1 (stored at 0x008660e4, with 0x008660e8/ec/f0 set to eax with al = '-'). The selector then becomes
// -1, bit 0x02 of [esi + 0x89] is cleared and [0x00954169] = 0xff. The registers are those the glyph
// routine leaves; the flags are those of the final `and byte` (or of the initial compare when the
// value is not below the limit).
// FUNCTION: GP4 0x005155fb
void __cdecl FUN_005155fb(gp4::Regs* r) {
    const int32_t value = GP4_GLOBAL(int32_t, 0x0066d860);
    if (value >= 0x959000) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(static_cast<uint32_t>(value), 0x959000u));
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    GP4_GLOBAL(uint32_t, 0x0088fe14) = 4u;
    GP4_GLOBAL(uint8_t, 0x0088fd94) = 0u;
    GP4_GLOBAL(uint8_t, 0x0088fd95) = 0u;
    GP4_GLOBAL(uint8_t, 0x0088fd96) = 0u;
    GP4_GLOBAL(uint8_t, 0x0088fd97) = 0u;
    GP4_GLOBAL(uint32_t, 0x0088fde0) = static_cast<uint32_t>(value);

    // glyph 1: high nibble of byte +2
    uint32_t hi = static_cast<uint32_t>(GP4_GLOBAL(uint8_t, 0x0088fde2)) >> 4;
    GP4_GLOBAL(uint32_t, 0x008660dc) = (c.eax & 0xffffff00u) | (hi + 0x30u);
    c.eax = (c.eax & 0xffffff00u) | (hi + 0x30u);
    gp4::call_regs(0x0051f3bd, c);

    GP4_GLOBAL(uint8_t, 0x0088fd96) = static_cast<uint8_t>(GP4_GLOBAL(uint8_t, 0x0088fd96) + 5u);

    // glyph 2: low nibble of byte +2
    const uint32_t b2 = GP4_GLOBAL(uint8_t, 0x0088fde2);
    const uint32_t glyph2 = (b2 & 0xfu) + 0x30u;
    GP4_GLOBAL(uint32_t, 0x008660e0) = (c.eax & 0xffffff00u) | glyph2;
    c.eax = (c.eax & 0xffffff00u) | glyph2;
    gp4::call_regs(0x0051f3bd, c);

    // glyph 3: high nibble of byte +1, then the three '-' slots
    const uint32_t b1 = static_cast<uint32_t>(GP4_GLOBAL(uint8_t, 0x0088fde1)) >> 4;
    const uint32_t upper = c.eax & 0xffffff00u;
    GP4_GLOBAL(uint32_t, 0x008660e4) = upper | (b1 + 0x30u);
    GP4_GLOBAL(uint32_t, 0x008660e8) = upper | 0x2du;
    GP4_GLOBAL(uint32_t, 0x008660ec) = upper | 0x2du;
    GP4_GLOBAL(uint32_t, 0x008660f0) = upper | 0x2du;
    c.eax = upper | (b1 + 0x30u);
    gp4::call_regs(0x0051f3bd, c);

    GP4_GLOBAL(uint32_t, 0x0088fe14) = 0xffffffffu;
    const uint8_t cleared = static_cast<uint8_t>(GP4_FIELD(uint8_t, c.esi, 0x89) & 0xfdu);
    GP4_FIELD(uint8_t, c.esi, 0x89) = cleared;
    GP4_GLOBAL(uint8_t, 0x00954169) = 0xffu;

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(cleared));
}
GP4_IMPL(0x005155fb, FUN_005155fb, "regs(eax:u32, esi:ptr[0xa0]:bytes, edi:ptr[0x100]:bytes) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=readout_00515187+glyph_0051d329")
