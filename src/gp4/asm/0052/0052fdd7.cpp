#include <gp4/gp4.h>
#include <gp4/flags.h>

// Menu item handler for the event edx = 2 (activation); any other event only leaves the flags of
// `cmp edx, 2`. esi = the item record (+0xd width selector, +0xe the cell it edits). The item
// handler 0x0052d5f8 runs, [0x0081e4fc] becomes 0xff and 0x0052fe95 refreshes the page. The cell
// value (0x00539944) indexes the 0x3c-byte records at 0x00827160: when the record's byte +5 is 3 and
// the busy byte [0x008270c7] is clear, the confirmation 0x0053c8c8 runs with esi = 0x00827082; if it
// answers 1 the cell is set to 0 (0x00539a13) and the page refreshed again, otherwise the busy byte
// is set to 0xff. The screen redraw 0x00527f81 + 0x0053cd0f follows inside pushal/popal (registers
// restored, flags kept) and edx comes back 2.
// FUNCTION: GP4 0x0052fdd7
void __cdecl FUN_0052fdd7(gp4::Regs* r) {
    const uint32_t event = r->edx;
    const uint32_t decide = gp4::flags::sub32(event, 2u);
    if (event != 2u) {
        r->eflags = gp4::flags::merge(r->eflags, decide);
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.eflags = gp4::flags::merge(r->eflags, decide);

    const uint32_t item = r->esi;
    gp4::call_regs(0x0052d5f8, c);
    GP4_GLOBAL(uint8_t, 0x0081e4fc) = 0xff;
    gp4::call_regs(0x0052fe95, c);
    c.esi = item;
    c.ebx = GP4_FIELD(uint32_t, item, 0xe);
    gp4::call_regs(0x00539944, c);

    const uint32_t scaled = c.eax * 0x3cu;
    const uint32_t entry = scaled + 0x00827160u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(scaled, 0x00827160u));
    c.eax = entry;
    const uint32_t kind = GP4_FIELD(uint8_t, entry, 5);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(kind, 3u));
    if (kind == 3u) {
        const uint32_t busy = GP4_GLOBAL(uint8_t, 0x008270c7);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(busy, 0u));
        if (busy == 0u) {
            const uint32_t savedEbx = c.ebx;
            const uint32_t savedEsi = c.esi;
            c.esi = 0x00827082u;
            gp4::call_regs(0x0053c8c8, c);
            c.esi = savedEsi;
            c.ebx = savedEbx;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 1u));
            if (c.eax == 1u) {
                c.eax = 0u;
                gp4::call_regs(0x00539a13, c);
                gp4::call_regs(0x0052fe95, c);
            } else {
                GP4_GLOBAL(uint8_t, 0x008270c7) = 0xff;
            }
        }
    }

    gp4::Regs d = c;
    gp4::call_regs(0x00527f81, d);
    gp4::call_regs(0x0053cd0f, d);

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = 2u;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = gp4::flags::merge(r->eflags, d.eflags);
}
GP4_IMPL(0x0052fdd7, FUN_0052fdd7, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32{=2,2,0,1,3}, esi:ptr[0x40]:layout=mitem1_0052d5f8, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=menu_0052d5f8; emu=skip:win32 PeekMessageA")
