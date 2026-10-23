#include <gp4/gp4.h>

// Wrapper: loads ebx = 0x17, ebp = 0x1a, eax = 0, edx = 0 and runs the device-slot routine
// 0x0051d1d0 (gated on byte [0x7ad844] == 0xff). Registers and flags are whatever it leaves.
// FUNCTION: GP4 0x00515ecc
void __cdecl FUN_00515ecc(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.ebx = 0x17u;
    c.ebp = 0x1au;
    c.eax = 0u;
    c.edx = 0u;
    gp4::call_regs(0x0051d1d0, c);
    *r = c;
}
GP4_IMPL(0x00515ecc, FUN_00515ecc, "regs() -> (eax, ebx, edx, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32")
