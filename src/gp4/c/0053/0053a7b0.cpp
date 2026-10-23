#include <gp4/gp4.h>
#include <gp4/flags.h>

// Menu item draw wrapper (`pushal ... popal`, so every register comes back and only the flags of
// the last callee remain). esi = a menu item record. Calls 0x0054cb71 (eax = 0), the item redraw
// 0x0053a805, then, unless bit 4 of the item byte +0x1f is set, loads the colour 0x7fff (0x5298
// when bit 5 is set) for 0x0054cc96, passes ebx = (word [+8] + word [+4]) / 2 and esi = dword
// [+0x12] to 0x0054d1ad and runs 0x0054d707 and 0x0054d211; finally 0x0054cb71 with eax = 1.
// FUNCTION: GP4 0x0053a7b0
void __cdecl FUN_0053a7b0(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    c.eax = 0u;
    gp4::call_regs(0x0054cb71, c);
    gp4::call_regs(0x0053a805, c);

    const uint32_t item = c.esi;
    const uint32_t bits = GP4_FIELD(uint8_t, item, 0x1f);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(bits & 0x10u));
    if ((bits & 0x10u) == 0u) {
        c.eax = 0x7fffu;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(bits & 0x20u));
        if ((bits & 0x20u) != 0u) {
            c.eax = 0x5298u;
        }
        gp4::call_regs(0x0054cc96, c);

        const uint32_t word8 = GP4_FIELD(uint16_t, item, 8);
        const uint32_t word4 = GP4_FIELD(uint16_t, item, 4);
        const uint32_t sum = word8 + word4;
        c.eax = word4;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(word8, word4));
        // shr ebx, 1: CF = the bit shifted out, OF = the old sign bit
        uint32_t shr = gp4::flags::logic32(sum >> 1);
        if ((sum & 1u) != 0u) shr |= gp4::CF;
        if ((sum & 0x80000000u) != 0u) shr |= 0x800u;
        c.ebx = sum >> 1;
        c.eflags = gp4::flags::merge(c.eflags, shr);
        c.esi = GP4_FIELD(uint32_t, item, 0x12);
        gp4::call_regs(0x0054d1ad, c);
        gp4::call_regs(0x0054d707, c);
        gp4::call_regs(0x0054d211, c);
    }
    c.eax = 1u;
    gp4::call_regs(0x0054cb71, c);

    // popal: registers back, flags from the last callee
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0053a7b0, FUN_0053a7b0, "regs(ebx:u32, ecx:u32, edx:u32, esi:u32{=0x843040,0x843066,0x84308c,0x8430b2,0x8430d8,0x8430fe,0x843128,0x843152,0x84317c,0x8431a6,0x8431d0,0x8431fa,0x843224}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=menu_0084300a+list_00549db9")
