#include <gp4/gp4.h>
#include <gp4/flags.h>

// Queues a draw node for the item record at esi and draws the eight texts of the pointer table at
// 0x00828214. The words +4, +6, +8 and +0xa (ebx, eax, ebp, ecx) go into the sorted pool list with
// 0x00549db9; ebx then becomes the mean of the words +4 and +8. Eight times (ecx counts 8..1, edi walks
// the table): pushal, set the text row from eax with 0x0054cbd1, esi = the table entry, store the counter
// at [0x00669e58], draw the text with 0x0054d211, popal, eax += 0x12. pushal/popal restore every register;
// the flags are those of the final `dec ecx` (CF kept from `add edi, 4`).
// FUNCTION: GP4 0x00533fcc
void __cdecl FUN_00533fcc(gp4::Regs* r) {
    const uint32_t record = r->esi;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.ebx = GP4_FIELD(uint16_t, record, 4);
    c.eax = GP4_FIELD(uint16_t, record, 6);
    c.ebp = GP4_FIELD(uint16_t, record, 8);
    c.ecx = GP4_FIELD(uint16_t, record, 0xa);
    gp4::call_regs(0x0054a1d7, c);
    gp4::call_regs(0x00549db9, c);

    // add ebx, ebp; shr ebx, 1
    const uint32_t sum = c.ebx + c.ebp;
    const uint32_t middle = sum >> 1;
    uint32_t flags = gp4::flags::logic32(middle);
    if ((sum & 1u) != 0u) {
        flags |= gp4::flags::CF;
    }
    c.ebx = middle;
    c.eflags = gp4::flags::merge(c.eflags, flags);

    uint32_t counter = 8u;
    uint32_t cursor = 0x00828214u;
    uint32_t row = c.eax;
    do {
        // pushal
        gp4::Regs d = c;
        d.eax = row;
        d.ecx = counter;
        d.edi = cursor;
        gp4::call_regs(0x0054cbd1, d);
        d.esi = GP4_FIELD(uint32_t, cursor, 0);
        GP4_GLOBAL(uint32_t, 0x00669e58) = d.ecx;
        gp4::call_regs(0x0054d707, d);
        gp4::call_regs(0x0054d211, d);

        // popal; add eax, 0x12; add edi, 4; dec ecx
        row += 0x12u;
        flags = gp4::flags::dec32(counter, gp4::flags::add32(cursor, 4u));
        cursor += 4u;
        counter -= 1u;
        c.eflags = gp4::flags::merge(d.eflags, flags);
    } while (counter != 0u);

    // popal
    r->eflags = gp4::flags::merge(r->eflags, flags);
}
GP4_IMPL(0x00533fcc, FUN_00533fcc, "regs(esi:ptr[0x40]:{4:u16,6:u16,8:u16,0xa:u16}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_00549db9+pool_00549db9+textout_0054d211; gfields={0x00828214*8/4:ptr[0x40]:u8{=0x20,0x41,0x42,0}, 0x00822248:i32{=0,100,0x4000,0x8000,0x10000,0x10100}}")
