#include <gp4/gp4.h>

// Zeroes the force values of both effect slots (0x006f2d54/58 and 0x006f2d64/68), then runs the
// force-feedback update 0x0051e380 so the effects are stopped. The callee is a plain `ret`-ending
// routine that only sometimes writes eax, ecx and edx (inside the effect routine), so the register
// block is passed through it and every register it leaves is handed back to the caller.
// FUNCTION: GP4 0x0051e4c5
void __cdecl FUN_0051e4c5(gp4::Regs* r) {
    GP4_GLOBAL(uint32_t, 0x006f2d54) = 0u;
    GP4_GLOBAL(uint32_t, 0x006f2d58) = 0u;
    GP4_GLOBAL(uint32_t, 0x006f2d64) = 0u;
    GP4_GLOBAL(uint32_t, 0x006f2d68) = 0u;
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x0051e380, c);
    r->eax = c.eax;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->eflags = c.eflags;
}
GP4_IMPL(0x0051e4c5, FUN_0051e4c5, "regs(eax:u32) -> (eax, ecx, edx, cf, pf, af, zf, sf, of); globals=layout=cf_0041a2b2+ffb_0051e380")
