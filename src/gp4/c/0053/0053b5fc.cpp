#include <gp4/gp4.h>
#include <gp4/flags.h>

// Menu-item caption (pushal/popal wrapper): colour 0x7fff (0x0054cc96, which also stores ebx/ecx/edx), a flag byte
// of 1 stored with 0x0054cb4a, then the control sequence 07 01 00 written at edi = 0x00823100 (0x0054dc18)
// followed by the circuit-name text with id [0x007ad894] + 0xa7c expanded by the interpreter 0x0054d798. With the
// item record in esi, ebx = the midpoint (word +4 + word +8) >> 1 is the text position, the text at 0x00823100 is
// drawn with 0x0054d211 and the flag byte is reset to 0. popal restores every general register; the flags are
// those 0x0054cb4a leaves, i.e. the last flag writer before it.
// FUNCTION: GP4 0x0053b5fc
void __cdecl FUN_0053b5fc(gp4::Regs* r) {
    const uint32_t item = r->esi;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.eax = 0x7fffu;
    gp4::call_regs(0x0054cc96, c);
    c.eax = (c.eax & ~0xffu) | 1u;
    gp4::call_regs(0x0054cb4a, c);
    c.edi = 0x00823100u;
    gp4::call_regs(0x0054dc18, c);

    const uint32_t circuit = GP4_GLOBAL(uint32_t, 0x007ad894);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(circuit, 0xa7cu));
    c.esi = circuit + 0xa7cu;
    gp4::call_regs(0x0054d798, c);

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

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0053b5fc, FUN_0053b5fc, "regs(ebx:u32, ecx:u32, edx:u32, esi:ptr[0x20]:bytes) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=textout_0054d211+trk_007ad894+cname_00838236+script_0053b570")
