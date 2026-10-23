#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws a menu item (esi) unless bit 4 of the flag byte [esi + 0x1f] is set (then the flags of that `test`
// are all that remains). The four words +4, +6, +8, +0xa (ebx, eax, ebp, ecx) go through the frame drawer
// 0x0053a1d4; the text colour is 0x7fff, or 0x5298 when bit 5 of the flag byte is set (0x0054cc96); the
// string pointer of text id [esi + 0x12] is looked up (0x0054d1ad). The width routine 0x0054d6f2 that
// should return the text width is a bare `ret`, so `mov edx, eax` copies the colour just set: edx is never
// zero and the label is always drawn (the zero-width skip is dead): x = ebx - edx - 8, y = eax (0x0054cb7e),
// the text through 0x0054d211, ebp moved up by 0x10 around the empty hook 0x0054a1d7 first. Then the node is
// queued with 0x00549db9 and the colour is reset to 0x7fff. pushal/popal restore every register; the flags
// are those the last 0x0054cc96 leaves.
// FUNCTION: GP4 0x0053a15d
void __cdecl FUN_0053a15d(gp4::Regs* r) {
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
    c.ebx = GP4_FIELD(uint16_t, record, 4);
    c.eax = GP4_FIELD(uint16_t, record, 6);
    c.ebp = GP4_FIELD(uint16_t, record, 8);
    c.ecx = GP4_FIELD(uint16_t, record, 0xa);
    gp4::call_regs(0x0053a1d4, c);

    const uint32_t savedEax = c.eax;
    c.eax = 0x7fffu;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(GP4_FIELD(uint8_t, record, 0x1f) & 0x20u));
    if ((GP4_FIELD(uint8_t, record, 0x1f) & 0x20u) != 0u) {
        c.eax = 0x5298u;
    }
    gp4::call_regs(0x0054cc96, c);

    c.esi = GP4_FIELD(uint32_t, record, 0x12);
    gp4::call_regs(0x0054d1ad, c);
    gp4::call_regs(0x0054d6f2, c);
    c.edx = c.eax;
    c.eax = savedEax;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.edx));
    if (c.edx != 0u) {
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.ebx, c.edx));
        c.ebx -= c.edx;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.ebx, 8u));
        c.ebx -= 8u;
        const uint32_t savedEbp = c.ebp;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.ebp, 0x10u));
        c.ebp -= 0x10u;
        gp4::call_regs(0x0054a1d7, c);
        c.ebp = savedEbp;

        gp4::Regs d = c;
        gp4::call_regs(0x0054d70a, d);
        gp4::call_regs(0x0054cb7e, d);
        gp4::call_regs(0x0054d211, d);
        c.eflags = d.eflags;
    }

    gp4::call_regs(0x00549db9, c);
    c.eax = 0x7fffu;
    gp4::call_regs(0x0054cc96, c);

    r->eflags = c.eflags;
}
GP4_IMPL(0x0053a15d, FUN_0053a15d, "regs(edx:u32, esi:ptr[0x40]:{4:u16,6:u16,8:u16,0xa:u16,0xc:u8{=0,1,2},0x12:u32[0..0xc3f],0x1f:u8{=0,0x10,0x20,0x30,0x80,0x90,0xa0,0xb0}}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_00549db9+pool_00549db9+textout_0054d211+script_all_00835846+sel_0053aab9; gfields={0x00822248:i32{=0,100,0x4000,0x8000,0x10000,0x10100}}")
