#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws the label of a menu item record (esi, text pointer in edx) unless bit 4 of the flag byte [esi + 0x1f]
// is set (then the flags of that `test` are all that remains). The text colour is 0x6f7b, or 0x3a31 when bit 5
// of the flag byte is set (0x0054cc96); the item's four words +4, +6, +8, +0xa (ebx, eax, ebp, ecx) go into the
// draw list with 0x0053a0d3; the text position is x = word +4 plus 8 (one more when bit 7 of the flag byte is
// set, which also moves y = word +6 down by one) and is set with 0x0054cb7e; the text at edx is drawn with
// 0x0054d211; finally the colour is reset to 0x7fff. pushal/popal restore every register; the flags are those
// the last 0x0054cc96 leaves.
// FUNCTION: GP4 0x0053bf57
void __cdecl FUN_0053bf57(gp4::Regs* r) {
    const uint32_t record = r->esi;
    if ((GP4_FIELD(uint8_t, record, 0x1f) & 0x10u) != 0u) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(GP4_FIELD(uint8_t, record, 0x1f) & 0x10u));
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(GP4_FIELD(uint8_t, record, 0x1f) & 0x10u));
    c.eax = 0x6f7bu;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(GP4_FIELD(uint8_t, record, 0x1f) & 0x20u));
    if ((GP4_FIELD(uint8_t, record, 0x1f) & 0x20u) != 0u) {
        c.eax = 0x3a31u;
    }
    gp4::call_regs(0x0054cc96, c);

    const uint32_t text = c.edx;
    c.eax = 3u;
    gp4::call_regs(0x0054cb71, c);

    c.ebx = GP4_FIELD(uint16_t, record, 4);
    c.eax = GP4_FIELD(uint16_t, record, 6);
    c.ebp = GP4_FIELD(uint16_t, record, 8);
    c.ecx = GP4_FIELD(uint16_t, record, 0xa);
    gp4::call_regs(0x0053a0d3, c);
    gp4::call_regs(0x0054d70a, c);

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.ebx, 8u));
    c.ebx += 8u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(GP4_FIELD(uint8_t, record, 0x1f) & 0x80u));
    if ((GP4_FIELD(uint8_t, record, 0x1f) & 0x80u) != 0u) {
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(c.ebx, c.eflags));
        c.ebx += 1u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(c.eax, c.eflags));
        c.eax += 1u;
    }
    gp4::call_regs(0x0054cb7e, c);

    c.esi = text;
    gp4::call_regs(0x0054d211, c);
    c.eax = 1u;
    gp4::call_regs(0x0054cb71, c);
    c.eax = 0x7fffu;
    gp4::call_regs(0x0054cc96, c);

    r->eflags = c.eflags;
}
GP4_IMPL(0x0053bf57, FUN_0053bf57, "regs(ebx:u32, ecx:u32, edx:ptr[0x40]:u8{=0x20,0x41,0x42,0}, esi:ptr[0x40]:{4:u16,6:u16,8:u16,0xa:u16,0xc:u8{=0,1,2},0x1f:u8{=0,0x10,0x20,0x30,0x80,0x90,0xa0,0xb0}}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_00549db9+pool_00549db9+textout_0054d211; gfields={0x00822248:i32{=0,100,0x4000,0x8000,0x10000,0x10100}}")
