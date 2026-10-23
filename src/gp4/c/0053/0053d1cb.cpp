#include <gp4/gp4.h>

// Six routines in a row, each handing its registers to the next: 0x0054cbd1 (range-checks eax against the
// limit 0x822248 and stores it), 0x0054cc96 (called with eax = 0x6739: stores the packed colour and the
// doubled ebx/ecx/edx block), 0x0054d1ad (esi = a string-table index, replaced by the string address),
// 0x0054d708 (a bare `ret`), 0x0054d211 (pushal-wrapped call of the debug-log writer 0x004fd820) and
// 0x0054cc96 again with eax = 0x7fff. Registers and flags come back from the last call.
// FUNCTION: GP4 0x0053d1cb
void __cdecl FUN_0053d1cb(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x0054cbd1, c);
    c.eax = 0x6739;
    gp4::call_regs(0x0054cc96, c);
    gp4::call_regs(0x0054d1ad, c);
    gp4::call_regs(0x0054d708, c);
    gp4::call_regs(0x0054d211, c);
    c.eax = 0x7fff;
    gp4::call_regs(0x0054cc96, c);
    *r = c;
}
GP4_IMPL(0x0053d1cb, FUN_0053d1cb, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32[0..0x3ff]) -> (eax, esi, cf, pf, af, zf, sf, of); globals=fuzz:i32")
