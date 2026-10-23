#include <gp4/gp4.h>

// Five routines in a row, each handing its registers to the next: 0x0054cb7e (stores ebx and range-checks
// eax), 0x0054cb71 (a register-neutral hook, called with eax = 0), 0x0054d1ad (esi = a string-table
// index, replaced by the string address), 0x0054d211 (pushal-wrapped call of the debug-log writer
// 0x004fd820) and 0x0054cb71 again with eax = 1. Registers and flags come back from the last call.
// FUNCTION: GP4 0x0053cf8c
void __cdecl FUN_0053cf8c(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x0054cb7e, c);
    c.eax = 0;
    gp4::call_regs(0x0054cb71, c);
    gp4::call_regs(0x0054d1ad, c);
    gp4::call_regs(0x0054d211, c);
    c.eax = 1;
    gp4::call_regs(0x0054cb71, c);
    *r = c;
}
GP4_IMPL(0x0053cf8c, FUN_0053cf8c, "regs(eax:u32, ebx:u32, esi:u32[0..0x3ff]) -> (eax, esi, cf, pf, af, zf, sf, of); globals=fuzz:i32")
