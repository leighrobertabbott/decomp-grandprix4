#include <gp4/gp4.h>
#include <gp4/flags.h>

// eax is saved around the whole routine. 0x005345c1 (CF set = the control check failed) picks the argument of the
// pushal-wrapped call 0x00503670 (stdcall, one argument): 1 after clearing the byte 0x007ab17e when the check
// passed, 0 when it failed. popal / pop eax restore every register; the flags are those 0x00503670 leaves.
// FUNCTION: GP4 0x00534871
void __cdecl FUN_00534871(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    gp4::call_regs(0x005345c1, c);
    if ((c.eflags & gp4::flags::CF) != 0u) {
        const uint32_t args[1] = {0u};
        gp4::call_regs_stdcall(0x00503670, c, args);
    } else {
        GP4_GLOBAL(uint8_t, 0x007ab17e) = 0u;
        const uint32_t args[1] = {1u};
        gp4::call_regs_stdcall(0x00503670, c, args);
    }
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00534871, FUN_00534871, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=ctl_007ab548+mask_005345c1")
