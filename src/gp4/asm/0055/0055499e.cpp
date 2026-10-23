#include <gp4/gp4.h>
#include <gp4/flags.h>

// Fills one nibble pair of a record byte: where the cell has no bit of `mask` set, `source & mask` is ORed in.
// Returns the value the original leaves in dl (unchanged when the nibble was already set).
static uint32_t fillNibble(uint32_t record, uint32_t offset, uint32_t mask, uint32_t source, uint32_t dl) {
    const uint32_t cell = GP4_FIELD(uint8_t, record, offset);
    if ((cell & mask) != 0u) {
        return dl;
    }
    const uint32_t value = source & mask;
    GP4_FIELD(uint8_t, record, offset) = static_cast<uint8_t>(cell | value);
    return value;
}

// Per-record shade pass over the 0x160-byte track ring records edi .. ebp (do-while, at least one record),
// under one pushal/popal: only the flags of the final `cmp edi, ebp` escape. For each record the angle word
// +0 is turned into two cosine-table lookups (0x007c5c5c, Q14 words): |angle +/- 0x4000 - [0x008911f6]| >> 2,
// even-masked. The two words (and the swapped pair) go through the 4-bit mapper 0x0055485e (esi = 1, 1, 2 or 3,
// 3 when bit 2 of the byte +0x48 is set), which shifts the nibbles into ebx; 0x00554949 biases bh; the empty
// nibbles of the record bytes +0x58, +0x59 and +0x5a are then filled from bh, bl and 0xff, the neighbour pass
// 0x00554e66 runs for the record and 0x005548b4 sets the side bit in the dword +0x48.
// FUNCTION: GP4 0x0055499e
void __cdecl FUN_0055499e(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;


    for (;;) {
        const uint32_t record = c.edi;
        const uint16_t angle = GP4_FIELD(uint16_t, record, 0);
        const uint16_t reference = GP4_GLOBAL(uint16_t, 0x008911f6);

        uint16_t up = static_cast<uint16_t>(static_cast<uint16_t>(angle + 0x4000u) - reference);
        if ((up & 0x8000u) != 0u) {
            up = static_cast<uint16_t>(0u - up);
        }
        up = static_cast<uint16_t>(up >> 2);
        const uint16_t high = GP4_ARRAY(uint16_t, 0x007c5c5c)[(up & 0xfffeu) >> 1];
        c.ecx = high;

        uint16_t down = static_cast<uint16_t>(static_cast<uint16_t>(angle - 0x4000u) - reference);
        if ((down & 0x8000u) != 0u) {
            down = static_cast<uint16_t>(0u - down);
        }
        down = static_cast<uint16_t>(down >> 2);
        const uint16_t low = GP4_ARRAY(uint16_t, 0x007c5c5c)[(down & 0xfffeu) >> 1];
        c.eax = low;

        const uint32_t savedEbp = c.ebp;
        c.ebp = (c.ebp & 0xffff0000u) | low;

        c.esi = 1u;
        c.eax = (c.eax & 0xffff0000u) | (c.ecx & 0xffffu);
        gp4::call_regs(0x0055485e, c);
        c.esi = 1u;
        c.eax = (c.eax & 0xffff0000u) | (c.ebp & 0xffffu);
        gp4::call_regs(0x0055485e, c);

        const uint32_t stage = ((GP4_FIELD(uint8_t, record, 0x48) & 4u) != 0u) ? 3u : 2u;
        c.esi = stage;
        c.eax = (c.eax & 0xffff0000u) | (c.ecx & 0xffffu);
        gp4::call_regs(0x0055485e, c);
        c.esi = stage;
        {
            const uint32_t fromAx = c.eax & 0xffffu;
            const uint32_t fromBp = c.ebp & 0xffffu;
            c.eax = (c.eax & 0xffff0000u) | fromBp;
            c.ebp = (c.ebp & 0xffff0000u) | fromAx;
        }
        gp4::call_regs(0x0055485e, c);

        gp4::call_regs(0x00554949, c);

        uint32_t dl = c.edx & 0xffu;
        const uint32_t bh = (c.ebx >> 8) & 0xffu;
        const uint32_t bl = c.ebx & 0xffu;
        dl = fillNibble(record, 0x58, 0x0fu, bh, dl);
        dl = fillNibble(record, 0x58, 0xf0u, bh, dl);
        dl = fillNibble(record, 0x59, 0x0fu, bl, dl);
        dl = fillNibble(record, 0x59, 0xf0u, bl, dl);
        dl = fillNibble(record, 0x5a, 0x0fu, 0xffu, dl);
        dl = fillNibble(record, 0x5a, 0xf0u, 0xffu, dl);
        c.edx = (c.edx & 0xffffff00u) | dl;

        gp4::call_regs(0x00554e66, c);
        gp4::call_regs(0x005548b4, c);

        c.ebp = savedEbp;
        c.edi = record + 0x160u;
        if (!(c.edi < c.ebp)) {
            break;
        }
    }

    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(c.edi, c.ebp));
}
GP4_IMPL(0x0055499e, FUN_0055499e, "regs(edi:rec[0x8943a0,0x160,1..4], ebp:rel[edi,0x160,1..3]) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=geom_008943a0+span_00551227+w6_008943a0+words_008943a0; gfields={0x0089123e*4/2:i16, 0x00891236*4/2:i16, 0x00811924:u32, 0x00891214:u32, 0x00891218:u32, 0x008943e8*8/0x160:u32{=0,4,0x10000000,0x08000004,0x1000000c}, 0x00866ecc:u32{=0x894660,0x8947c0,0x894920,0x894a80,0x894be0,0x894d40,0x894ea0}, 0x00891500:u32{=0x894500,0x894660,0x8947c0,0x894920,0x894a80,0x894be0,0x894d40}, 0x00866ef8:u32{=0x8947c0,0x894920,0x894a80,0x894be0,0x894d40,0x894ea0}, 0x00866ec4:u32{=0x160}, 0x008943fb*8/0x160:u8{=0,0x0f,0xf0,0x11,0,0x10,0x01}, 0x008943fc*8/0x160:u8{=0,0x0f,0xf0,0x11,0,0x10,0x01}, 0x008943fd*8/0x160:u8{=0,0x0f,0xf0,0x11,0,0x10,0x01}, 0x008943fe*8/0x160:u8{=0,0x0f,0xf0,0x11,0,0x10,0x01}, 0x008943ff*8/0x160:u8{=0,0x0f,0xf0,0x11,0,0x10,0x01}, 0x008943f8*8/0x160:u8{=0,0x0f,0xf0,0x11,0,0x10,0x01}, 0x008943f9*8/0x160:u8{=0,0x0f,0xf0,0x11,0,0x10,0x01}, 0x008943fa*8/0x160:u8{=0,0x0f,0xf0,0x11,0,0x10,0x01}}")
