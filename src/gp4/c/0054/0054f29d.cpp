#include <gp4/gp4.h>
#include <gp4/flags.h>

// Circuit caption for the item record in esi (pushal/popal wrapper). Colour 0x7fff (0x0054cc96), flag byte 1
// (0x0054cb4a), the item's words +4, +6, +8, +0xa (ebx, eax, ebp, ecx) go into the sorted draw list (0x00549db9,
// after the empty routine 0x00531b3d), ebx = (word +4 + word +8) >> 1. Inside a nested pushal/popal 0x0054cbd1
// runs and the circuit text with id [0x007ad894] + 0xa7c is drawn (0x0054d1ad lookup, empty 0x0054d707,
// 0x0054d211). Back in the outer frame eax += 0x12, 0x0054cbd1 runs again and the text with id
// [0x007ad894] + 0xac0 is drawn the same way; finally the flag byte is reset to 0. popal restores every
// general register; the flags are those of the last callee (0x0054cb4a).
// FUNCTION: GP4 0x0054f29d
void __cdecl FUN_0054f29d(gp4::Regs* r) {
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

    c.ebx = GP4_FIELD(uint16_t, item, 4);
    c.eax = GP4_FIELD(uint16_t, item, 6);
    c.ebp = GP4_FIELD(uint16_t, item, 8);
    c.ecx = GP4_FIELD(uint16_t, item, 0xa);
    gp4::call_regs(0x00531b3d, c);
    gp4::call_regs(0x00549db9, c);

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
    c.eflags = gp4::flags::merge(c.eflags, arith);

    const uint32_t circuit = GP4_GLOBAL(uint32_t, 0x007ad894);

    // nested pushal ... popal: only the flags survive
    gp4::Regs inner = c;
    gp4::call_regs(0x0054cbd1, inner);
    inner.eflags = gp4::flags::merge(inner.eflags, gp4::flags::add32(circuit, 0xa7cu));
    inner.esi = circuit + 0xa7cu;
    gp4::call_regs(0x0054d1ad, inner);
    gp4::call_regs(0x0054d707, inner);
    gp4::call_regs(0x0054d211, inner);
    c.eflags = inner.eflags;

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.eax, 0x12u));
    c.eax += 0x12u;
    gp4::call_regs(0x0054cbd1, c);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(circuit, 0xac0u));
    c.esi = circuit + 0xac0u;
    gp4::call_regs(0x0054d1ad, c);
    gp4::call_regs(0x0054d707, c);
    gp4::call_regs(0x0054d211, c);
    c.eax = c.eax & ~0xffu;
    gp4::call_regs(0x0054cb4a, c);

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0054f29d, FUN_0054f29d, "regs(ebx:u32, ecx:u32, edx:u32, esi:ptr[0x20]:{4:u16,6:u16,8:u16,0xa:u16}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_00549db9+pool_00549db9+trk_007ad894+script_all_00835846+textout_0054d211; gfields={0x00822248:i32{=0,100,0x4000,0x8000,0x10000,0x10100}}")
