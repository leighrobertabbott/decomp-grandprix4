#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws a menu item's label (esi) unless bit 4 of the flag byte [esi + 0x1f] is set (then the flags of that
// `test` are all that remains). The text colour is 0x7fff, or 0x5298 when bit 5 of the flag byte is set
// (0x0054cc96). The four words +4, +6, +8, +0xa (ebx, eax, ebp, ecx) go through the frame drawer 0x0053a1d4;
// the string pointer of text id [esi + 0x12] is looked up (0x0054d1ad). The width routine 0x0054d6f2 is a
// bare `ret`, so the label x is ebp = ebx + 0x1d + eax (eax = the item's word +6): the node is queued
// with 0x00549db9 (the hook 0x0054a1d7 first), then x = ebx + 0x1b, y = eax is set (0x0054cb7e), the text
// printed (0x0054d211) and the colour reset to 0x7fff (0x0054cc96). The empty routines 0x0054cb71,
// 0x0054d70a, 0x0054a1d7 are called as the original does. pushal/popal restore every register; the flags
// are those the last 0x0054cc96 leaves.
// FUNCTION: GP4 0x0053a30e
void __cdecl FUN_0053a30e(gp4::Regs* r) {
    const uint32_t record = r->esi;
    const uint32_t bits = GP4_FIELD(uint8_t, record, 0x1f);
    if ((bits & 0x10u) != 0u) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(bits & 0x10u));
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(bits & 0x20u));
    c.eax = (bits & 0x20u) != 0u ? 0x5298u : 0x7fffu;
    gp4::call_regs(0x0054cc96, c);

    c.ebx = GP4_FIELD(uint16_t, record, 4);
    c.eax = GP4_FIELD(uint16_t, record, 6);
    c.ebp = GP4_FIELD(uint16_t, record, 8);
    c.ecx = GP4_FIELD(uint16_t, record, 0xa);
    gp4::call_regs(0x0053a1d4, c);

    const uint32_t wordSix = c.eax;
    c.eax = 0u;
    gp4::call_regs(0x0054cb71, c);
    c.eax = wordSix;

    c.esi = GP4_FIELD(uint32_t, record, 0x12);
    gp4::call_regs(0x0054d1ad, c);
    gp4::call_regs(0x0054d6f2, c);

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.ebx, 0x1du));
    c.ebp = c.ebx + 0x1du;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.ebp, c.eax));
    c.ebp += c.eax;
    c.eax = wordSix;

    gp4::call_regs(0x0054a1d7, c);
    gp4::call_regs(0x00549db9, c);
    gp4::call_regs(0x0054d70a, c);

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.ebx, 0x1bu));
    c.ebx += 0x1bu;
    gp4::call_regs(0x0054cb7e, c);
    gp4::call_regs(0x0054d211, c);

    c.eax = 0x7fffu;
    gp4::call_regs(0x0054cc96, c);
    c.eax = 1u;
    gp4::call_regs(0x0054cb71, c);

    r->eflags = c.eflags;
}
GP4_IMPL(0x0053a30e, FUN_0053a30e, "regs(edx:u32, esi:ptr[0x40]:{4:u16,6:u16,8:u16,0xa:u16,0xc:u8{=0,1,2},0x12:u32[0..0xc3f],0x1f:u8{=0,0x10,0x20,0x30,0x80,0x90,0xa0,0xb0}}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_00549db9+pool_00549db9+textout_0054d211+script_all_00835846+sel_0053aab9; gfields={0x00822248:i32{=0,100,0x4000,0x8000,0x10000,0x10100}}")
