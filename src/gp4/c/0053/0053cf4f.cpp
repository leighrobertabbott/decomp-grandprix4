#include <gp4/gp4.h>

// A run of eight calls, each handing its registers to the next: 0x0054cbd1 (range-checks eax),
// 0x0054cc96 with eax = 0x1f1f, the empty save/restore 0x0054cb71 with eax = 0, 0x0054d1ad (esi = a
// string-table index, replaced by the string address), the bare `ret` 0x0054d708, 0x0054d211
// (pushal-wrapped debug-log writer of the string), 0x0054cc96 with eax = 0x7fff and 0x0054cb71 with
// eax = 1. Registers and flags come back from the last calls (eax = 1, esi = the string address).
// FUNCTION: GP4 0x0053cf4f
void __cdecl FUN_0053cf4f(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x0054cbd1, c);
    c.eax = 0x1f1fu;
    gp4::call_regs(0x0054cc96, c);
    c.eax = 0u;
    gp4::call_regs(0x0054cb71, c);
    gp4::call_regs(0x0054d1ad, c);
    gp4::call_regs(0x0054d708, c);
    gp4::call_regs(0x0054d211, c);
    c.eax = 0x7fffu;
    gp4::call_regs(0x0054cc96, c);
    c.eax = 1u;
    gp4::call_regs(0x0054cb71, c);
    *r = c;
}
GP4_IMPL(0x0053cf4f, FUN_0053cf4f, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32[0..0x3ff]) -> (eax, esi, cf, pf, af, zf, sf, of); globals=fuzz:i32")
