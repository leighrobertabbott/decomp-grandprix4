#include <gp4/gp4.h>
#include <gp4/flags.h>

// Failure exit of the temp-file cache routines: pushal; esi = 0x538421; call the empty report
// routine 0x0054e232; popal (every register back, flags are not restored); stc; ret.
// The routine leaves every register as the caller passed it; the flags are the caller's with CF set.
// FUNCTION: GP4 0x00538432
void __cdecl FUN_00538432(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.esi = 0x00538421u;
    gp4::call_regs(0x0054e232, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags | gp4::flags::CF);
}
GP4_IMPL(0x00538432, FUN_00538432, "regs() -> (cf)")
