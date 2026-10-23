#include <gp4/gp4.h>

// Dead debug hook: `jmp` over an inline 12-byte message to `pushal; mov esi, <message 0x54fda2>;
// call 0x54e232; popal; ret`. 0x54e232 is a bare `ret`, so every register and flag is left as the
// caller set it; the message pointer is only handed to that empty routine.
// FUNCTION: GP4 0x0054fda0
void __cdecl FUN_0054fda0(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.esi = 0x0054fda2u;
    gp4::call_regs(0x0054e232, c);
}
GP4_IMPL(0x0054fda0, FUN_0054fda0, "regs() -> ()")
