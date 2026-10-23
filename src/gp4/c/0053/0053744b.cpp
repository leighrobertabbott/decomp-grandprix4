#include <gp4/gp4.h>
#include <gp4/flags.h>

// `pushal ; call 0x0054ec64 ; popal ; ret`: flushes the pending-amount flag [0x00838e88] (adds the
// amount to the running total). popal restores every general register to its entry value, so only
// the flags of the callee's last flag writer remain.
// FUNCTION: GP4 0x0053744b
void __cdecl FUN_0053744b(gp4::Regs* r) {
    gp4::Regs c = *r;
    gp4::call_regs(0x0054ec64, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0053744b, FUN_0053744b, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32")
