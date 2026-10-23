#include <gp4/gp4.h>
#include <gp4/flags.h>

// Menu value-text item (pushal/popal wrapper) for the item record in esi. After the empty save/restore 0x0054cb71
// (eax = 0) and the slider redraw 0x0053a805, unless bit 4 of the flag byte +0x1f is set: the colour is 0x7fff, or
// 0x5298 when bit 5 is set (0x0054cc96); ebx = the midpoint (word +4 + word +8) >> 1 is the text position; the value
// cell pointed to by the dword +0xe is loaded with 0x00539944; value + dword [+0x12] is the text id, replaced by
// the string address with 0x0054d1ad; the empty routine 0x0054d707 runs and the text is drawn with 0x0054d211.
// Finally 0x0054cb71 runs with eax = 1. popal restores every general register; the flags are those of the last
// callee, or of the `test byte [esi + 0x1f], 0x10` when the item is hidden.
// FUNCTION: GP4 0x0053a898
void __cdecl FUN_0053a898(gp4::Regs* r) {
    const uint32_t item = r->esi;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.eax = 0u;
    gp4::call_regs(0x0054cb71, c);
    gp4::call_regs(0x0053a805, c);

    const uint32_t bits = GP4_FIELD(uint8_t, item, 0x1f);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(bits & 0x10u));
    if ((bits & 0x10u) == 0u) {
        c.eax = 0x7fffu;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(bits & 0x20u));
        if ((bits & 0x20u) != 0u) {
            c.eax = 0x5298u;
        }
        gp4::call_regs(0x0054cc96, c);

        const uint32_t sum = GP4_FIELD(uint16_t, item, 8) + GP4_FIELD(uint16_t, item, 4);
        const uint32_t half = sum >> 1;
        uint32_t arith = gp4::flags::logic32(half);
        if ((sum & 1u) != 0u) {
            arith |= gp4::flags::CF;
        }
        if ((sum & 0x80000000u) != 0u) {
            arith |= gp4::flags::OF;
        }
        c.eax = GP4_FIELD(uint16_t, item, 4);
        c.eflags = gp4::flags::merge(c.eflags, arith);

        c.ebx = GP4_FIELD(uint32_t, item, 0xe);
        gp4::call_regs(0x00539944, c);
        c.ebx = half;

        const uint32_t value = c.eax;
        const uint32_t textId = GP4_FIELD(uint32_t, item, 0x12);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(value, textId));
        c.eax = value + textId;
        c.esi = c.eax;
        gp4::call_regs(0x0054d1ad, c);
        gp4::call_regs(0x0054d707, c);
        gp4::call_regs(0x0054d211, c);
    }

    c.eax = 1u;
    gp4::call_regs(0x0054cb71, c);

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0053a898, FUN_0053a898, "regs(ebx:u32, ecx:u32, edx:u32, esi:u32{=0x843040,0x843066,0x84308c,0x8430b2,0x8430d8,0x8430fe,0x843128,0x843152,0x84317c,0x8431a6,0x8431d0,0x8431fa,0x843224}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=menu_0084300a+list_00549db9+script_all_00835846+textout_0054d211; gfields={0x007ab544:u32{=0,1,2,3,4,5,6,7}, 0x0081e4f8:u32{=0,1,2,3,4,5,6,7}}")
