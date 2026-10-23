#include <gp4/gp4.h>
#include <gp4/flags.h>

// Event handler: loads ebx = 0x16, ebp = 0x19, eax = 0, edx = 0 and runs the 2-D overlay element draw
// gate 0x0051d1d0 (element group 0x19, record 0, element record 0x16, frame 0). The gate's pushal
// thunk restores every register, so the four loaded values stay in the registers and the caller sees
// the flags the gate leaves.
// FUNCTION: GP4 0x00515eb2
void __cdecl FUN_00515eb2(gp4::Regs* r) {
    r->ebx = 0x16u;
    r->ebp = 0x19u;
    r->eax = 0u;
    r->edx = 0u;
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x0051d1d0, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00515eb2, FUN_00515eb2, "regs() -> (eax, ebx, edx, ebp, cf, pf, af, zf, sf, of); globals=layout=gfx_0051d1df")
