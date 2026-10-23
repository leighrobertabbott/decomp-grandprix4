#include <gp4/gp4.h>
#include <gp4/flags.h>

// Circuit-info caption (pushal/popal wrapper), a sibling of 0x0053b5fc: colour 0x1f1f (0x0054cc96), flag byte 1
// (0x0054cb4a), the control sequence at edi = 0x00823100 (0x0054dc18), then three texts expanded by the
// interpreter 0x0054d798 - ids [0x007ad894] + 0xae2, 0xb3b and [0x007ad894] + 0xb7a - and the closing
// 0x0054dc27. With the item record in esi, ebx = the midpoint (word +4 + word +8) >> 1 is the text position, the
// text at 0x00823100 is drawn with 0x0054d211, the flag byte is reset to 0 and the colour is set back to
// 0x7fff. popal restores every general register; the flags are those 0x0054cc96 leaves last.
// FUNCTION: GP4 0x0053b4c1
void __cdecl FUN_0053b4c1(gp4::Regs* r) {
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

    c.esi = 0xb3bu;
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
GP4_IMPL(0x0053b4c1, FUN_0053b4c1, "regs(ebx:u32, ecx:u32, edx:u32, esi:ptr[0x20]:bytes) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=textout_0054d211+trk_007ad894; gfields={0x008383ce*17/4:ptr[32]:u8{=0,1,2,3,5,6,7,8,9,0xa,0xb,0xc,0xd,0xe,0xf,0x10,0x11,0x12,0x13,0x14,0x20,0x41,0x7f,0x80,0xff}, 0x00838532:ptr[32]:u8{=0,1,2,3,5,6,7,8,9,0xa,0xb,0xc,0xd,0xe,0xf,0x10,0x11,0x12,0x13,0x14,0x20,0x41,0x7f,0x80,0xff}, 0x0083862e*17/4:ptr[32]:u8{=0,1,2,3,5,6,7,8,9,0xa,0xb,0xc,0xd,0xe,0xf,0x10,0x11,0x12,0x13,0x14,0x20,0x41,0x7f,0x80,0xff}}")
