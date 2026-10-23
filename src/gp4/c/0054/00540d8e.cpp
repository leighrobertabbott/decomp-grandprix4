#include <gp4/gp4.h>
#include <gp4/flags.h>

// Multiplayer menu item refresh (pushal/popal wrapper). 0x0053cb41 first runs the handler of every item of the
// current menu. The flag mask for the item chain at 0x008491e0 is 0xe when the menu mode [0x007ab020] is 0; in
// the other modes it is 3 when the slot of the player id [0x00b1bb40] (0x00541d06) exists and has kind 1, else 0.
// 0x0053e4db applies the mask (eax) to the chain, then 0x00540f61 re-codes the menu items and 0x00541059 stores
// the selected index when every used slot has kind 1. popal restores every register; the flags are those 0x00541059
// leaves.
// FUNCTION: GP4 0x00540d8e
void __cdecl FUN_00540d8e(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x0053cb41, c);
    c.ebx = 0u;
    c.ecx = 0xc0u;
    const uint8_t mode = GP4_GLOBAL(uint8_t, 0x007ab020);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0u));
    if (mode == 0u) {
        c.ebx = 0xeu;
    } else {
        c.eax = GP4_GLOBAL(uint32_t, 0x00b1bb40);
        gp4::call_regs(0x00541d06, c);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
        if (c.eax != 0u) {
            const uint8_t kind = GP4_FIELD(uint8_t, c.eax, 0x14);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(kind, 1u));
            if (kind == 1u) {
                c.ebx = 3u;
            }
        }
    }
    c.esi = 0x008491e0u;
    c.eax = c.ebx;
    gp4::call_regs(0x0053e4db, c);
    gp4::call_regs(0x00540f61, c);
    gp4::call_regs(0x00541059, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00540d8e, FUN_00540d8e, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, edi:u32, ebp:u32) -> (cf, pf, af, zf, sf, of); globals=layout=menu_0084300a+sel_0053d8c5+slots_00541d5a+kind_00541cdb+slotsel_00540884+host_00b1bb40; gfields={0x007ab020:u8{0,1,1,1,5}, 0x0082fffd:u8{=0}}")
