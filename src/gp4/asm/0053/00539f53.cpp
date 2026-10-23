#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws a menu item's centred label (esi) unless bit 4 of the flag byte [esi + 0x1f] is set (then the
// flags of that `test` are all that remains). The text colour is 0x6f7b, or 0x3a31 when bit 5 of the flag
// byte is set (0x0054cc96). The four words +4, +6, +8, +0xa (ebx, eax, ebp, ecx) go through the frame
// drawer 0x00539feb; the label x is the middle of the box, (ebx + ebp) >> 1 (+1 together with y = eax + 1
// when bit 7 of the flag byte is set), y = eax is stored by 0x0054cbd1 (the empty 0x0054d709 before it).
// The string pointer of text id [esi + 0x12] is looked up (0x0054d1ad), the empty 0x0054d707 called and
// the text printed (0x0054d211); for id 0x89f the empty routine 0x0054cb71 is called around the printing
// with eax = 5 (inside a pushal/popal) and eax = 1. The colour is reset to 0x7fff (0x0054cc96).
// pushal/popal restore every register; the flags are those the last 0x0054cc96 leaves.
// FUNCTION: GP4 0x00539f53
void __cdecl FUN_00539f53(gp4::Regs* r) {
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

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(bits & 0x10u));
    c.eax = 0x6f7bu;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(bits & 0x20u));
    if ((bits & 0x20u) != 0u) {
        c.eax = 0x3a31u;
    }
    gp4::call_regs(0x0054cc96, c);

    c.ebx = GP4_FIELD(uint16_t, record, 4);
    c.eax = GP4_FIELD(uint16_t, record, 6);
    c.ebp = GP4_FIELD(uint16_t, record, 8);
    c.ecx = GP4_FIELD(uint16_t, record, 0xa);
    gp4::call_regs(0x00539feb, c);
    gp4::call_regs(0x0054d709, c);

    c.ebx = (c.ebx + c.ebp) >> 1;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(bits & 0x80u));
    if ((bits & 0x80u) != 0u) {
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(c.ebx, c.eflags));
        c.ebx += 1u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::inc32(c.eax, c.eflags));
        c.eax += 1u;
    }
    gp4::call_regs(0x0054cbd1, c);

    c.esi = GP4_FIELD(uint32_t, record, 0x12);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.esi, 0x89fu));
    if (c.esi == 0x89fu) {
        gp4::Regs t = c;
        t.eax = 5u;
        gp4::call_regs(0x0054cb71, t);
        gp4::call_regs(0x0054d1ad, c);
        gp4::call_regs(0x0054d707, c);
        gp4::call_regs(0x0054d211, c);
        c.eax = 1u;
        gp4::call_regs(0x0054cb71, c);
    } else {
        gp4::call_regs(0x0054d1ad, c);
        gp4::call_regs(0x0054d707, c);
        gp4::call_regs(0x0054d211, c);
    }

    c.eax = 0x7fffu;
    gp4::call_regs(0x0054cc96, c);

    r->eflags = c.eflags;
}
GP4_IMPL(0x00539f53, FUN_00539f53, "regs(ebx:u32, ecx:u32, edx:u32, esi:ptr[0x40]:{4:u16,6:u16,8:u16,0xa:u16,0xc:u8{=0,1,2},0x12:u32{=0x89f,0,1,2,0x100,0xc3f},0x1f:u8{=0,0x10,0x20,0x30,0x80,0x90,0xa0,0xb0}}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_00549db9+pool_00549db9+textout_0054d211+script_all_00835846+sel_0053aab9; gfields={0x00822248:i32{=0,100,0x4000,0x8000,0x10000,0x10100}}")
