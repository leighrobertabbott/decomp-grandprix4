#include <gp4/gp4.h>
#include <gp4/flags.h>

// Caption with three texts for the item record in esi (pushal/popal wrapper). Colour 0x1f1f (0x0054cc96), flag
// byte 1 (0x0054cb4a), the control sequence 07 01 00 is written at edi = 0x00823100 (0x0054dc18) and the text
// interpreter 0x0054d798 appends the texts with ids [0x007ad894] + 0xae2, 0x271 and [0x007ad894] + 0xb7a;
// 0x0054dc27 closes the string. With the item record ebx = (word +4 + word +8) >> 1 is the text position, the
// empty routines 0x0054d70a and 0x0054d707 run, the text is drawn with 0x0054d211, the flag byte is reset to 0
// and the colour set back to 0x7fff. popal restores every general register; the flags are those of the last
// 0x0054cc96.
// FUNCTION: GP4 0x0053b43b
void __cdecl FUN_0053b43b(gp4::Regs* r) {
    const uint32_t item = r->esi;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.eax = 0x1f1fu;
    gp4::call_regs(0x0054cc96, c);
    c.eax = (c.eax & ~0xffu) | 1u;
    gp4::call_regs(0x0054cb4a, c);
    c.edi = 0x00823100u;
    gp4::call_regs(0x0054dc18, c);

    const uint32_t circuit = GP4_GLOBAL(uint32_t, 0x007ad894);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(circuit, 0xae2u));
    c.esi = circuit + 0xae2u;
    gp4::call_regs(0x0054d798, c);
    c.esi = 0x271u;
    gp4::call_regs(0x0054d798, c);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(circuit, 0xb7au));
    c.esi = circuit + 0xb7au;
    gp4::call_regs(0x0054d798, c);
    gp4::call_regs(0x0054dc27, c);

    c.esi = item;
    c.ebx = GP4_FIELD(uint16_t, item, 4);
    c.eax = GP4_FIELD(uint16_t, item, 6);
    c.ebp = GP4_FIELD(uint16_t, item, 8);
    c.ecx = GP4_FIELD(uint16_t, item, 0xa);
    gp4::call_regs(0x0054d70a, c);

    const uint32_t sum = c.ebx + c.ebp;
    const uint32_t half = sum >> 1;
    uint32_t arith = gp4::flags::logic32(half);
    if ((sum & 1u) != 0u) {
        arith |= gp4::flags::CF;
    }
    if ((sum & 0x80000000u) != 0u) {
        arith |= gp4::flags::OF;
    }
    c.ebx = half;
    c.esi = 0x00823100u;
    c.eflags = gp4::flags::merge(c.eflags, arith);
    gp4::call_regs(0x0054d707, c);
    gp4::call_regs(0x0054d211, c);

    c.eax = c.eax & ~0xffu;
    gp4::call_regs(0x0054cb4a, c);
    c.eax = 0x7fffu;
    gp4::call_regs(0x0054cc96, c);

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0053b43b, FUN_0053b43b, "regs(ebx:u32, ecx:u32, edx:u32, esi:ptr[0x20]:{4:u16,6:u16,8:u16,0xa:u16}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=textout_0054d211+trk_007ad894+script_all_00835846")
