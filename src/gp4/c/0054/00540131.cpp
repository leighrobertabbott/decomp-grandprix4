#include <gp4/gp4.h>
#include <gp4/flags.h>

// pushal/popal wrapper of the multiplayer front-end refresh: the used-slot count (0x005419ea) doubled is
// stored in [0x0083081c], then 0x00540159 (picks the item mask and walks the static item chain), 0x00540f61
// (re-codes the menu items 0x812/0x813/0x92b and 0x80e/0x810) and, when the used-slot count is two or more,
// 0x00541059 (stores the selected index when every used slot has kind 1). popal restores every register;
// the flags are those of `cmp eax, 2` (fewer than two slots) or of 0x00541059.
// FUNCTION: GP4 0x00540131
void __cdecl FUN_00540131(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x005419ea, c);
    const uint32_t slots = c.eax;
    c.eax = slots << 1;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(slots, slots) & ~gp4::flags::AF);   // shl eax, 1
    GP4_GLOBAL(uint32_t, 0x0083081c) = c.eax;
    gp4::call_regs(0x00540159, c);
    gp4::call_regs(0x00540f61, c);
    gp4::call_regs(0x005419ea, c);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 2u));
    if (c.eax >= 2u) {
        gp4::call_regs(0x00541059, c);
    }
    r->eflags = c.eflags;
}
GP4_IMPL(0x00540131, FUN_00540131, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=slots_00541d5a+kind_00541cdb+slotsel_00540884+host_00b1bb40+flags_0084869c")
