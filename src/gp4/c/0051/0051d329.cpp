#include <gp4/gp4.h>
#include <gp4/flags.h>

// Text-cursor state machine and 7x8 glyph writer of the HUD readouts; al is the character. The cursor is the byte
// pair column [0x0088fd94] / line [0x0088fd95] with the pixel offsets [0x0088fd96] / [0x0088fd97].
//  - Escape state [0x0088fd9b] != 0 (set by 0x1f): [0x0088fd9c] counts the following characters; the first becomes
//    the column, the second the line and ends the escape (dl = the new count, flags of `cmp dl, 2`).
//  - 0x1f starts an escape; 0x7f copies the colour flag byte [0x0088fd9e] to [0x0088fd9a] and steps the column back by 2.
//  - Any other character draws the glyph at 0x007a8ac0 + (al - 0x20) * 8 (8 rows, 7 pixels wide, bit 6 first) at
//    byte offset ((line * 8 + yoff) & 0xff) * pitch + (column * 7 + xoff) + 1 of the surface [0x00874ee4] (pitch
//    [0x00875254], copied to [0x00875414]): set bits take the colour [0x0088fda0], clear bits the colour
//    [0x0088fd9f] unless the sign bit of [0x0088fd9e] is set. With [0x007ad869] != 0 the glyph is drawn by 0x004a97c0
//    instead (glyph pointer, erase byte, row and column in 0x00a69880 / 0x00a69884 / 0x00a69878 / 0x00a6987c).
//    The column then advances (wrapping to 0 at 0x5a).
// Registers and flags are those the original leaves (the software path ends with ecx = 0, dl = dh = 0, esi / edi past
// the glyph and the cell, ebp = the row; the flags are those of the final `cmp al, 0x5a`).
// FUNCTION: GP4 0x0051d329
void __cdecl FUN_0051d329(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint32_t escape = GP4_GLOBAL(uint8_t, 0x0088fd9b);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(escape));
    if (escape != 0u) {
        const uint8_t count = static_cast<uint8_t>(GP4_GLOBAL(uint8_t, 0x0088fd9c) + 1u);
        GP4_GLOBAL(uint8_t, 0x0088fd9c) = count;
        c.edx = (c.edx & ~0xffu) | count;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(count, 2u));
        if (count == 2u) {
            GP4_GLOBAL(uint8_t, 0x0088fd95) = static_cast<uint8_t>(c.eax);
            GP4_GLOBAL(uint8_t, 0x0088fd9b) = 0u;
        } else {
            GP4_GLOBAL(uint8_t, 0x0088fd94) = static_cast<uint8_t>(c.eax);
        }
        *r = c;
        return;
    }

    const uint32_t ch = c.eax & 0xffu;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(ch, 0x1fu));
    if (ch == 0x1fu) {
        GP4_GLOBAL(uint8_t, 0x0088fd9b) = static_cast<uint8_t>(ch);
        GP4_GLOBAL(uint8_t, 0x0088fd9c) = 0u;
        *r = c;
        return;
    }
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(ch, 0x7fu));
    if (ch == 0x7fu) {
        const uint8_t column = GP4_GLOBAL(uint8_t, 0x0088fd94);
        const uint8_t once = static_cast<uint8_t>(column - 1u);
        GP4_GLOBAL(uint8_t, 0x0088fd9a) = GP4_GLOBAL(uint8_t, 0x0088fd9e);
        const uint8_t twice = static_cast<uint8_t>(once - 1u);
        GP4_GLOBAL(uint8_t, 0x0088fd94) = twice;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(once, 1u));
        *r = c;
        return;
    }

    // Draw the glyph.
    const uint32_t column = GP4_GLOBAL(uint8_t, 0x0088fd94);
    const uint32_t xOffset = (GP4_GLOBAL(uint8_t, 0x0088fd96) & 0xffu) + column * 7u;
    GP4_GLOBAL(uint32_t, 0x00a6987c) = xOffset;
    c.ecx = xOffset;
    const uint32_t glyph = 0x007a8ac0u + (((ch - 0x20u) & 0xffu) << 3);
    c.esi = glyph;
    const uint32_t row = (static_cast<uint32_t>(GP4_GLOBAL(uint8_t, 0x0088fd95)) << 3) + GP4_GLOBAL(uint8_t, 0x0088fd97);
    c.ebp = row;
    GP4_GLOBAL(uint32_t, 0x00a69878) = row;
    const uint32_t pitch = GP4_GLOBAL(uint32_t, 0x00875254);
    GP4_GLOBAL(uint32_t, 0x00875414) = pitch;
    const uint64_t product = static_cast<uint64_t>(row & 0xffu) * GP4_GLOBAL(uint32_t, 0x00875414);
    const uint32_t productLow = static_cast<uint32_t>(product);
    const uint32_t productHigh = static_cast<uint32_t>(product >> 32);
    c.edi = GP4_GLOBAL(uint32_t, 0x00874ee4) + productLow + xOffset + 1u;
    const uint8_t background = GP4_GLOBAL(uint8_t, 0x0088fd9f);
    const uint8_t foreground = GP4_GLOBAL(uint8_t, 0x0088fda0);
    const uint8_t flagByte = GP4_GLOBAL(uint8_t, 0x0088fd9e);
    c.eax = (productLow & 0xffff0000u) | (static_cast<uint32_t>(background) << 8) | foreground;
    c.ebx = (c.ebx & ~0xffu) | flagByte;
    c.edx = productHigh;

    const uint32_t hardware = GP4_GLOBAL(uint8_t, 0x007ad869);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(hardware, 0u));
    if (hardware != 0u) {
        GP4_GLOBAL(uint32_t, 0x00a69880) = c.esi;
        GP4_GLOBAL(uint8_t, 0x00a69884) = flagByte;
        gp4::call_regs(0x004a97c0, c);
    } else {
        uint32_t pixel = c.edi;
        const uint8_t* bits = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(glyph));
        for (uint32_t rows = 0u; rows != 8u; ++rows) {
            uint8_t shifted = static_cast<uint8_t>(bits[rows] << 1);
            for (uint32_t col = 0u; col != 7u; ++col) {
                const bool set = (shifted & 0x80u) != 0u;
                shifted = static_cast<uint8_t>(shifted << 1);
                if (set) {
                    GP4_FIELD(uint8_t, pixel, 0) = foreground;
                } else if ((flagByte & 0x80u) == 0u) {
                    GP4_FIELD(uint8_t, pixel, 0) = background;
                }
                ++pixel;
            }
            pixel += GP4_GLOBAL(uint32_t, 0x00875414);
            pixel -= 7u;
        }
        c.esi = glyph + 8u;
        c.edi = pixel;
        c.ecx = 0u;
        c.edx = productHigh & 0xffff0000u;
    }

    const uint8_t next = static_cast<uint8_t>(GP4_GLOBAL(uint8_t, 0x0088fd94) + 1u);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(next, 0x5au));
    const uint8_t wrapped = (next < 0x5au) ? next : static_cast<uint8_t>(0);
    GP4_GLOBAL(uint8_t, 0x0088fd94) = wrapped;
    c.eax = (c.eax & ~0xffu) | wrapped;
    *r = c;
}
GP4_IMPL(0x0051d329, FUN_0051d329, "regs(eax:u32{0x1f,0x7f,0x20,0x41,0x7e,0x30,0x39,0xff,0}, ebx:u32, ecx:u32, edx:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=readout_00515187+glyph_0051d329")
