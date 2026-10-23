#include <gp4/gp4.h>
#include <gp4/flags.h>

// shr by 1: CF = the bit shifted out, OF = the old sign bit, the rest from the result.
static inline uint32_t Shr1Flags(uint32_t value) {
    uint32_t flags = gp4::flags::logic32(value >> 1);
    if ((value & 1u) != 0u) {
        flags |= gp4::CF;
    }
    if ((value & 0x80000000u) != 0u) {
        flags |= 0x800u;
    }
    return flags;
}

// Menu value display (`pushal ... popal`: every register comes back, only the flags of the last
// callee remain). esi = the item record: words +4 (ebx), +6 (eax), +8 (ebp), +0xa (ecx) are its
// rectangle, +0xe points at the value cell whose width the record byte +0xd selects (0x00539944).
// With al = 1 for 0x0054cb4a the rectangle is inserted in the sorted list (0x00549db9, after the
// empty hook 0x0054a1d7), 0x0054d70a runs, the centre x = (ebx + ebp) / 2 is kept, and the value
// v selects two texts: script v + 0xa7c is expanded at 0x00823100 (edi), 0x0054dab4 runs, then script
// v + 0xac0; the text (esi = 0x00823100, ebx = centre) is drawn by 0x0054d707 / 0x0054d211 and
// 0x0054cb4a is called again with al = 0.
// FUNCTION: GP4 0x0053b3c8
void __cdecl FUN_0053b3c8(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    c.eax = (c.eax & 0xffffff00u) | 1u;
    gp4::call_regs(0x0054cb4a, c);

    const uint32_t item = c.esi;
    c.ebx = GP4_FIELD(uint16_t, item, 4);
    c.eax = GP4_FIELD(uint16_t, item, 6);
    c.ebp = GP4_FIELD(uint16_t, item, 8);
    c.ecx = GP4_FIELD(uint16_t, item, 0xa);
    gp4::call_regs(0x0054a1d7, c);
    gp4::call_regs(0x00549db9, c);
    gp4::call_regs(0x0054d70a, c);

    const uint32_t sum = c.ebx + c.ebp;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.ebx, c.ebp));
    c.eflags = gp4::flags::merge(c.eflags, Shr1Flags(sum));
    const uint32_t centre = sum >> 1;
    c.ebx = GP4_FIELD(uint32_t, c.esi, 0xe);
    gp4::call_regs(0x00539944, c);

    c.edi = 0x00823100u;
    c.esi = c.eax;
    const uint32_t value = c.esi;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(value, 0xa7cu));
    c.esi = value + 0xa7cu;
    gp4::call_regs(0x0054d798, c);
    gp4::call_regs(0x0054dab4, c);

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(value, 0xac0u));
    c.esi = value + 0xac0u;
    gp4::call_regs(0x0054d798, c);

    c.esi = 0x00823100u;
    c.ebx = centre;
    gp4::call_regs(0x0054d707, c);
    gp4::call_regs(0x0054d211, c);

    c.eax = c.eax & 0xffffff00u;
    gp4::call_regs(0x0054cb4a, c);

    // popal: registers back, flags from the last callee
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0053b3c8, FUN_0053b3c8, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, ebp:u32, esi:ptr[0x40]:{4:u16[0..300], 6:u16[0..300], 8:u16[0..300], 0xa:u16[0..300], 0xd:u8[0..2], 0xe:ptr[8]:{0:u8[0..0x7f]}}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_0054d798+script_all_00835846+script_0054dab4+list_00549db9+pool_00549db9+textout_0054d211")
