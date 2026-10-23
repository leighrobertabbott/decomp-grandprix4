#include <gp4/gp4.h>
#include <gp4/flags.h>

// Sets the current sample [0x0088f6cc] to 0x20 and releases it through 0x0051f271 (which preserves every
// register). Unless the byte [0x007ad868] is set, the stdcall no-op 0x0050a060 is then called with 0x20
// inside a pushal/popal pair. The byte [0x00b1d3e0] is cleared. Registers come back unchanged; the flags
// are those of the `cmp byte [0x007ad868], 0` (the call and push leave them alone).
// FUNCTION: GP4 0x00518dfd
void __cdecl FUN_00518dfd(gp4::Regs* r) {
    GP4_GLOBAL(uint32_t, 0x0088f6cc) = 0x20u;
    gp4::Regs c = *r;
    gp4::call_regs(0x0051f271, c);
    const uint8_t flag = GP4_GLOBAL(uint8_t, 0x007ad868);
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(flag, 0u));
    if (flag == 0u) {
        gp4::stdcall_<0x0050a060, void>(0x20);
    }
    GP4_GLOBAL(uint8_t, 0x00b1d3e0) = 0;
}
GP4_IMPL(0x00518dfd, FUN_00518dfd, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=full_00518b09+chan_005188f5+chan_00518654+snd_00518758")
