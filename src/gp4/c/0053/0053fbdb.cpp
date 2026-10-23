#include <gp4/gp4.h>
#include <gp4/flags.h>

// The shape gate needs both callee addresses as call targets: keep the two calls in separate helpers so the compiler
// does not fold them into one call with a selected address.
static __declspec(noinline) void RunStaleScan(gp4::Regs& c) {
    gp4::call_regs(0x0053fc08, c);
}

static __declspec(noinline) void RunSessionCheck(gp4::Regs& c) {
    gp4::call_regs(0x0053fcdf, c);
}

// Runs the stale-session check once: nothing happens when the guard byte [0x00830000] is already 0xff (the flags are
// those of `cmp byte, 0xff`). Otherwise the guard is set, 0x00541a0a compares the two session ids and the equal case
// runs the stale-entry scan 0x0053fc08, the unequal one 0x0053fcdf (pushal/popal around both: every register is
// restored); the guard is cleared again. The flags are those the callee leaves.
// FUNCTION: GP4 0x0053fbdb
void __cdecl FUN_0053fbdb(gp4::Regs* r) {
    const uint32_t guard = GP4_GLOBAL(uint8_t, 0x00830000);
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(guard, 0xffu));
    if (guard == 0xffu) {
        return;
    }
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    GP4_GLOBAL(uint8_t, 0x00830000) = 0xffu;
    gp4::call_regs(0x00541a0a, c);
    if ((c.eflags & gp4::ZF) != 0u) {
        RunStaleScan(c);
    } else {
        RunSessionCheck(c);
    }
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
    GP4_GLOBAL(uint8_t, 0x00830000) = 0u;
}
GP4_IMPL(0x0053fbdb, FUN_0053fbdb, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32; emu=skip:win32 PeekMessageA")
