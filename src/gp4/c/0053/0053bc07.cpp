#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws a driver record of the 0xe8-byte table at 0x007ab760 (record index [0x007ad894]) into the
// rectangle of the menu item esi (words +4 x, +6 y, +8, +0xa). Register routine: every register
// the callees leave stays visible.
//   - al = 1 into the byte at 0x00833cf3 (0x0054cb4a); under a pushal/popal pair the item's
//     rectangle (ebx, eax - 2, ebp, ecx) goes into the sorted draw list (0x00549db9, 0x0054a1d7);
//     the popal brings the registers back but keeps the flags the callees leave;
//   - the text cursor is put at (x, y) = (item x, item y) via 0x0054cb7e;
//   - the record's text at +0x2e is drawn (0x0054d211), the cursor x moves right by 0xa6, the number at
//     +0x54 is formatted (0x0052ad47) into the static buffer 0x00823100 and drawn;
//   - the cursor goes back by 0xa6 in x and down by 0xe, the buffer starts with the byte 0x28 followed
//     by the record's script at +0x46 (0x0054d7c0) and the text script 0xc2 (0x0054d798), drawn again;
//   - the cursor moves right by 0xa6 once more and the word at +0x58 is drawn (0x0052ae3a);
//   - al = 0 into 0x00833cf3.
// FUNCTION: GP4 0x0053bc07
static inline void set_arith(gp4::Regs& c, uint32_t arith) {
    c.eflags = gp4::flags::merge(c.eflags, arith);
}

void __cdecl FUN_0053bc07(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.eax = (c.eax & 0xffffff00u) | 1u;
    gp4::call_regs(0x0054cb4a, c);

    const uint32_t item = c.esi;
    c.ebx = GP4_FIELD(uint16_t, item, 4);
    c.eax = GP4_FIELD(uint16_t, item, 6);
    c.ebp = GP4_FIELD(uint16_t, item, 8);
    c.ecx = GP4_FIELD(uint16_t, item, 0xa);

    // pushal ... popal: only the flags survive the pair.
    const gp4::Regs saved = c;
    set_arith(c, gp4::flags::sub32(c.eax, 2u));
    c.eax -= 2u;
    gp4::call_regs(0x00549db9, c);
    gp4::call_regs(0x0054a1d7, c);
    const uint32_t keep = c.eflags;
    c.eax = saved.eax;
    c.ebx = saved.ebx;
    c.ecx = saved.ecx;
    c.edx = saved.edx;
    c.esi = saved.esi;
    c.edi = saved.edi;
    c.ebp = saved.ebp;
    c.eflags = keep;

    GP4_GLOBAL(uint32_t, 0x00822288) = c.ebx;
    GP4_GLOBAL(uint32_t, 0x0082228c) = c.eax;
    gp4::call_regs(0x0054cb7e, c);

    const uint32_t rec = GP4_GLOBAL(uint32_t, 0x007ad894) * 0xe8u;
    c.eax = rec + 0x007ab760u;
    set_arith(c, gp4::flags::add32(rec, 0x007ab760u));
    GP4_GLOBAL(uint32_t, 0x008236a4) = c.eax;
    c.esi = GP4_GLOBAL(uint32_t, 0x008236a4);
    set_arith(c, gp4::flags::add32(c.esi, 0x2eu));
    c.esi += 0x2eu;
    gp4::call_regs(0x0054d211, c);

    set_arith(c, gp4::flags::add32(GP4_GLOBAL(uint32_t, 0x00822288), 0xa6u));
    GP4_GLOBAL(uint32_t, 0x00822288) += 0xa6u;
    c.ebx = GP4_GLOBAL(uint32_t, 0x00822288);
    gp4::call_regs(0x0054cbca, c);

    c.esi = GP4_GLOBAL(uint32_t, 0x008236a4);
    c.eax = GP4_FIELD(uint32_t, c.esi, 0x54);
    gp4::call_regs(0x0052ad47, c);

    c.esi = 0x00823100u;
    gp4::call_regs(0x0054d211, c);

    set_arith(c, gp4::flags::sub32(GP4_GLOBAL(uint32_t, 0x00822288), 0xa6u));
    GP4_GLOBAL(uint32_t, 0x00822288) -= 0xa6u;
    set_arith(c, gp4::flags::add32(GP4_GLOBAL(uint32_t, 0x0082228c), 0xeu));
    GP4_GLOBAL(uint32_t, 0x0082228c) += 0xeu;
    c.ebx = GP4_GLOBAL(uint32_t, 0x00822288);
    c.eax = GP4_GLOBAL(uint32_t, 0x0082228c);
    gp4::call_regs(0x0054cb7e, c);

    c.edi = 0x00823100u;
    GP4_GLOBAL(uint8_t, 0x00823100) = 0x28;
    set_arith(c, gp4::flags::inc32(c.edi, c.eflags));
    c.edi += 1u;
    c.esi = GP4_GLOBAL(uint32_t, 0x008236a4);
    set_arith(c, gp4::flags::add32(c.esi, 0x46u));
    c.esi += 0x46u;
    gp4::call_regs(0x0054d7c0, c);

    c.esi = 0xc2u;
    gp4::call_regs(0x0054d798, c);

    c.esi = 0x00823100u;
    gp4::call_regs(0x0054d211, c);

    set_arith(c, gp4::flags::add32(GP4_GLOBAL(uint32_t, 0x00822288), 0xa6u));
    GP4_GLOBAL(uint32_t, 0x00822288) += 0xa6u;
    c.ebx = GP4_GLOBAL(uint32_t, 0x00822288);
    gp4::call_regs(0x0054cbca, c);

    c.esi = GP4_GLOBAL(uint32_t, 0x008236a4);
    c.eax = GP4_FIELD(uint16_t, c.esi, 0x58);
    gp4::call_regs(0x0052ae3a, c);

    c.eax &= 0xffffff00u;
    gp4::call_regs(0x0054cb4a, c);

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = c.eflags;
}
GP4_IMPL(0x0053bc07, FUN_0053bc07, "regs(eax:u32, edx:u32, esi:ptr[0x20]:bytes) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=trk_007ad894+script_0054d798+script_all_00835846+list_00549db9+pool_00549db9+textout_0054d211")
