#include <gp4/gp4.h>
#include <gp4/flags.h>

// Flags of the three-operand `imul r32, r32, imm` (oracle model): CF = OF = the 64-bit product does not
// fit the low dword, PF/ZF/SF come from the low dword, AF = 0.
static inline uint32_t imulFlags32(int64_t product) {
    const uint32_t low = static_cast<uint32_t>(product);
    const bool overflow = product != static_cast<int64_t>(static_cast<int32_t>(low));
    return (overflow ? (gp4::flags::CF | gp4::flags::OF) : 0u) | gp4::flags::szp(low, 32);
}

// Menu item handler for the datalog compare channel (items 0x8469ad / 0x8469d3, cell +0xe = 0x8312cc / 0x8312d0),
// a pushal/popal routine that draws the channel row of the item (esi = the item record). The item rectangle
// (words +4 x0, +6 key, +8 x1, +0xa y1) is registered in the sorted pool list (0x549db9) and the colour stack is
// opened (0x54cb71) and set to 0x1f1f (0x54cc96). The text cursor x [0x822288] is x0 + 2. The channel cell
// [[esi+0xe]] is an index into the 0x20-byte records from 0x830bb4 (negative: nothing is drawn). The row is the
// label with string id 0x351 (0x54d1a2), the number byte +7 (0x54d969, pad 0x16), the lap time dword +0x10
// (0x52ad37 formats it into 0x823100, 0x54d211 draws it) and then, when bit 5 of byte +9 is set, up to eight name
// characters of +0x14 (0x54d3a1), else the hour (+0xf, 12 hour clock with the labels 0x43 / 0x44), '.', and the
// minute (+0xe). The cursor is advanced by 0x2a and 0x54 between the fields and handed to 0x54cbca. The colour
// stack is closed again and the colour set to 0x7fff. popal restores every register; the flags are those the last
// colour call leaves.
// FUNCTION: GP4 0x00543467
void __cdecl FUN_00543467(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    const uint32_t item = r->esi;

    c.eax = 0u;
    gp4::call_regs(0x0054cb71, c);
    c.ebx = GP4_FIELD(uint16_t, item, 4);
    c.eax = GP4_FIELD(uint16_t, item, 6);
    c.ebp = GP4_FIELD(uint16_t, item, 8);
    c.ecx = GP4_FIELD(uint16_t, item, 0xa);
    gp4::call_regs(0x00549db9, c);
    const uint32_t key = c.eax;
    c.eax = 0u;
    gp4::call_regs(0x00531af4, c);
    c.eax = key;
    gp4::call_regs(0x00531b2e, c);
    gp4::call_regs(0x0054d70a, c);
    c.eax = 0x1f1fu;
    gp4::call_regs(0x0054cc96, c);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.ebx, 2u));
    c.ebx += 2u;
    GP4_GLOBAL(uint32_t, 0x00822288) = c.ebx;
    gp4::call_regs(0x0054cbca, c);

    c.eax = GP4_FIELD(uint32_t, GP4_FIELD(uint32_t, item, 0xe), 0);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
    if (static_cast<int32_t>(c.eax) >= 0) {
        c.eflags = gp4::flags::merge(c.eflags, imulFlags32(static_cast<int64_t>(static_cast<int32_t>(c.eax)) * 0x20));
        c.eax = c.eax * 0x20u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.eax, 0x00830bb4u));
        c.eax += 0x00830bb4u;
        c.edi = c.eax;
        const uint32_t record = c.edi;

        c.esi = 0x351u;
        gp4::call_regs(0x0054d1a2, c);
        c.eax = GP4_FIELD(uint8_t, record, 7);
        c.ebx = c.ebx & 0xffff0000u | 0x16u;
        gp4::call_regs(0x0054d969, c);

        uint32_t cursor = GP4_GLOBAL(uint32_t, 0x00822288);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(cursor, 0x2au));
        cursor += 0x2au;
        GP4_GLOBAL(uint32_t, 0x00822288) = cursor;
        c.ebx = cursor;
        gp4::call_regs(0x0054cbca, c);

        c.eax = GP4_FIELD(uint32_t, record, 0x10);
        gp4::call_regs(0x0052ad37, c);
        c.edi = record;
        c.esi = 0x00823100u;
        gp4::call_regs(0x0054d211, c);

        cursor = GP4_GLOBAL(uint32_t, 0x00822288);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(cursor, 0x54u));
        cursor += 0x54u;
        GP4_GLOBAL(uint32_t, 0x00822288) = cursor;
        c.ebx = cursor;
        gp4::call_regs(0x0054cbca, c);

        const uint32_t bits = GP4_FIELD(uint8_t, record, 9);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(bits & 0x20u));
        if ((bits & 0x20u) == 0u) {
            c.eax = GP4_FIELD(uint8_t, record, 0xf);
            c.esi = 0x43u;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 0xcu));
            if (c.eax >= 0xcu) {
                c.esi = 0x44u;
                if (c.eax != 0xcu) {
                    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 0xcu));
                    c.eax -= 0xcu;
                }
            }
            c.ebx = c.ebx & 0xffff0000u | 0x4016u;
            c.ecx = c.ecx & 0xffffff00u | 2u;
            gp4::call_regs(0x0054d969, c);
            c.eax = c.eax & 0xffffff00u | 0x2eu;
            gp4::call_regs(0x0054d3a1, c);
            c.eax = GP4_FIELD(uint8_t, record, 0xe);
            c.ebx = c.ebx & 0xffff0000u | 0x4016u;
            c.ecx = c.ecx & 0xffffff00u | 2u;
            gp4::call_regs(0x0054d969, c);
            gp4::call_regs(0x0054d1a2, c);
        } else {
            const uint32_t step = ((c.eflags & 0x400u) != 0u) ? 0xffffffffu : 1u;
            c.esi = record;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.esi, 0x14u));
            c.esi += 0x14u;
            c.ecx = 8u;
            for (;;) {
                const uint32_t ch = GP4_FIELD(uint8_t, c.esi, 0);
                c.eax = c.eax & 0xffffff00u | ch;
                c.esi += step;
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(ch, 0x20u));
                if (ch < 0x20u) {
                    break;
                }
                gp4::call_regs(0x0054d3a1, c);
                c.ecx -= 1u;
                if (c.ecx == 0u) {
                    break;
                }
            }
        }
    }

    c.eax = 1u;
    gp4::call_regs(0x0054cb71, c);
    c.eax = 0x7fffu;
    gp4::call_regs(0x0054cc96, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00543467, FUN_00543467, "regs(ebx:u32, ecx:u32, edx:u32, esi:u32{=0x8469ad,0x8469d3}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_00549db9+chan_008312cc+recs_005438a0+chanrec_00830bb4+script_0054d798+script_0052ad37+script_00543682+textout_0054d211+log_004fd730")
