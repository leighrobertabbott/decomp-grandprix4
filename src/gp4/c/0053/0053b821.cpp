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

// Menu item caption draw (`pushal ... popal`: every register comes back, only the flags of the
// last callee remain). esi = the item record: words +4 (ebx), +6 (eax), +8 (ebp), +0xa (ecx) are
// its rectangle. After 0x0052acfa, the text colour 0x7fff (0x0054cc96) and 0x00531af4 (eax = 0) the
// rectangle is inserted in the sorted list by 0x00549db9, 0x00531b2b runs and the rectangle is
// shrunk by one (ebx + 1, eax + 1, ebp - 1, ecx - 1) for the empty hook 0x0054a1d7; 0x0054d70a runs,
// the centre x = (ebx + ebp) / 2 is kept while 0x0052ae53 expands the text selected by the word
// [0x0082459c] into the buffer, and the text (esi = 0x00823100) is drawn by 0x0054d707 / 0x0054d211
// with ebx = the centre.
// FUNCTION: GP4 0x0053b821
void __cdecl FUN_0053b821(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    gp4::call_regs(0x0052acfa, c);
    c.eax = 0x7fffu;
    gp4::call_regs(0x0054cc96, c);
    c.eax = 0u;
    gp4::call_regs(0x00531af4, c);

    const uint32_t item = c.esi;
    c.ebx = GP4_FIELD(uint16_t, item, 4);
    c.eax = GP4_FIELD(uint16_t, item, 6);
    c.ebp = GP4_FIELD(uint16_t, item, 8);
    c.ecx = GP4_FIELD(uint16_t, item, 0xa);
    gp4::call_regs(0x00549db9, c);
    gp4::call_regs(0x00531b2b, c);

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(c.ebx, c.eflags));
    c.ebx += 1u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(c.eax, c.eflags));
    c.eax += 1u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::dec32(c.ebp, c.eflags));
    c.ebp -= 1u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::dec32(c.ecx, c.eflags));
    c.ecx -= 1u;
    gp4::call_regs(0x0054a1d7, c);
    gp4::call_regs(0x0054d70a, c);

    const uint32_t sum = c.ebx + c.ebp;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.ebx, c.ebp));
    c.eflags = gp4::flags::merge(c.eflags, Shr1Flags(sum));
    c.ebx = sum >> 1;
    const uint32_t centre = c.ebx;
    c.eax = GP4_GLOBAL(uint16_t, 0x0082459c);
    gp4::call_regs(0x0052ae53, c);
    c.esi = 0x00823100u;
    c.ebx = centre;
    gp4::call_regs(0x0054d707, c);
    gp4::call_regs(0x0054d211, c);

    // popal: registers back, flags from the last callee
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0053b821, FUN_0053b821, "regs(ebx:u32, ecx:u32, edx:u32, ebp:u32, esi:ptr[0x10]:{4:u16[0..300], 6:u16[0..300], 8:u16[0..300], 0xa:u16[0..300]}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_0054d798+script_all_00835846+textsel_00528c98+script_00545c84+list_00549db9+pool_00549db9+textout_0054d211")
