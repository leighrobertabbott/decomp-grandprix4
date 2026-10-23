#include <gp4/gp4.h>
#include <gp4/flags.h>

// Times a short busy wait with the performance counter: 0x0054e615 stores the start stamp, a loop of
// 0x3e8 push/pop ecx pairs burns time (ecx counts down to 0), and 0x0054e6f7 returns the elapsed
// ticks in eax. ebx and edx are preserved by the callees; ecx ends 0; the flags are those of
// 0x0054e6f7.
// FUNCTION: GP4 0x0054c8cd
void __cdecl FUN_0054c8cd(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x0054e615, c);
    for (uint32_t n = 0x3e8u; n != 0u; --n) {
    }
    c.ecx = 0u;
    gp4::call_regs(0x0054e6f7, c);
    r->eax = c.eax;
    r->ecx = c.ecx;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0054c8cd, FUN_0054c8cd, "regs() -> (eax, ecx, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=qpc_0054e733")
