#include <gp4/gp4.h>
#include <gp4/flags.h>

// Menu item handler for the event 2 in edx (any other event only leaves the flags of `cmp edx, 2`).
// It remembers the current setting byte [0x0081d615] in [0x0081d633], lets the item's own handler 0x0052d5f8 run
// (the menu screen loop; it may change the setting) and, when the setting changed, asks 0x0053c8c8 (esi =
// 0x0081da83) whether to keep the change: a nonzero answer restores the remembered byte, zero applies the new
// setting through 0x0052b96d and 0x0052e131. 0x0052bae5 (pushal/popal) redraws the options and edx comes back 2.
// Registers and flags thread through every callee.
// FUNCTION: GP4 0x0052c3e6
void __cdecl FUN_0052c3e6(gp4::Regs* r) {
    const uint32_t event = r->edx;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(event, 2u));
    if (event != 2u) {
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    const uint8_t current = GP4_GLOBAL(uint8_t, 0x0081d615);
    c.eax = (c.eax & 0xffffff00u) | current;
    GP4_GLOBAL(uint8_t, 0x0081d633) = current;
    gp4::call_regs(0x0052d5f8, c);

    const uint8_t remembered = GP4_GLOBAL(uint8_t, 0x0081d633);
    const uint8_t now = GP4_GLOBAL(uint8_t, 0x0081d615);
    c.eax = (c.eax & 0xffffff00u) | remembered;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(remembered, now));
    if (remembered != now) {
        c.esi = 0x0081da83u;
        gp4::call_regs(0x0053c8c8, c);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
        if (c.eax != 0u) {
            const uint8_t keep = GP4_GLOBAL(uint8_t, 0x0081d633);
            c.eax = (c.eax & 0xffffff00u) | keep;
            GP4_GLOBAL(uint8_t, 0x0081d615) = keep;
        } else {
            c.eax = GP4_GLOBAL(uint8_t, 0x0081d615);
            gp4::call_regs(0x0052b96d, c);
            gp4::call_regs(0x0052e131, c);
        }
    }
    gp4::call_regs(0x0052bae5, c);

    c.edx = 2u;
    *r = c;
}
GP4_IMPL(0x0052c3e6, FUN_0052c3e6, "regs(eax:u32, edx:u32{=2,2,0,1,3}, esi:ptr[0x40]:layout=mitem1_0052d5f8) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=menu_0052d5f8; emu=skip:win32 PeekMessageA")
