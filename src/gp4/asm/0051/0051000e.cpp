#include <gp4/gp4.h>
#include <gp4/flags.h>

// Range test on eax against the data range 0x0073d25c .. 0x007a88dc: both `jb` branches land on the
// same `ret`, so nothing is returned but the flags of the last compare executed. Below the lower
// bound that is `cmp eax, 0x73d25c`; otherwise `cmp eax, 0x7a88dc`.
// FUNCTION: GP4 0x0051000e
void __cdecl FUN_0051000e(gp4::Regs* r) {
    const uint32_t value = r->eax;
    uint32_t arith = gp4::flags::sub32(value, 0x0073d25cu);
    if (value >= 0x0073d25cu) {
        arith = gp4::flags::sub32(value, 0x007a88dcu);
    }
    r->eflags = gp4::flags::merge(r->eflags, arith);
}
GP4_IMPL(0x0051000e, FUN_0051000e, "regs(eax:u32{0x00400000,0x0073d25b,0x0073d25c,0x00740000,0x007a88db,0x007a88dc,0x00900000,0xffffffff}) -> (cf, pf, af, zf, sf, of)")
