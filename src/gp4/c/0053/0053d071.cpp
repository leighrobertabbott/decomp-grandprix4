#include <gp4/gp4.h>

// A run of ten calls, each handing its registers to the next: 0x0054cbd1 (range-checks eax),
// 0x0054cc96 with eax = 0x1f1f, the empty save/restore 0x0054cb71 with eax = 6, 0x0054cb4a with al = 1
// (stores al at 0x833cf3), 0x0054cbca (stores ebx at 0x833cc5), 0x0054d1ad (esi = a string-table index,
// replaced by the string address), 0x0054d211 (pushal-wrapped debug-log writer of the string),
// 0x0054cb4a with al = 0, 0x0054cc96 with eax = 0x7fff and 0x0054cb71 with eax = 1. Registers and flags
// come back from the last calls (eax = 1, esi = the string address).
// FUNCTION: GP4 0x0053d071
void __cdecl FUN_0053d071(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x0054cbd1, c);
    c.eax = 0x1f1fu;
    gp4::call_regs(0x0054cc96, c);
    c.eax = 6u;
    gp4::call_regs(0x0054cb71, c);
    c.eax = (c.eax & ~0xffu) | 1u;
    gp4::call_regs(0x0054cb4a, c);
    gp4::call_regs(0x0054cbca, c);
    gp4::call_regs(0x0054d1ad, c);
    gp4::call_regs(0x0054d211, c);
    c.eax = c.eax & ~0xffu;
    gp4::call_regs(0x0054cb4a, c);
    c.eax = 0x7fffu;
    gp4::call_regs(0x0054cc96, c);
    c.eax = 1u;
    gp4::call_regs(0x0054cb71, c);
    *r = c;
}
GP4_IMPL(0x0053d071, FUN_0053d071, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32[0..0x3ff]) -> (eax, esi, cf, pf, af, zf, sf, of); globals=fuzz:i32")
