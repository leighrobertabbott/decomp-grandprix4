#include <gp4/gp4.h>

// Six routines in a row, each handing its registers to the next: 0x0054cbd1 (range-checks eax),
// 0x0054cb71 (a register-neutral hook, called with eax = 0), 0x0054d1ad (esi = a string-table index,
// replaced by the string address), the empty routine 0x0054d708, 0x0054d211 (pushal-wrapped call of
// the debug-log writer 0x004fd820) and 0x0054cb71 again with eax = 1. Registers and flags come back
// from the last call.
// FUNCTION: GP4 0x0053d002
void __cdecl FUN_0053d002(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x0054cbd1, c);
    c.eax = 0;
    gp4::call_regs(0x0054cb71, c);
    gp4::call_regs(0x0054d1ad, c);
    gp4::call_regs(0x0054d708, c);
    gp4::call_regs(0x0054d211, c);
    c.eax = 1;
    gp4::call_regs(0x0054cb71, c);
    *r = c;
}
GP4_IMPL(0x0053d002, FUN_0053d002, "regs(eax:u32, esi:u32[0..0x3ff]) -> (eax, esi, cf, pf, af, zf, sf, of); globals=fuzz:i32")
