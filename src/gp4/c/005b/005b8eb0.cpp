#include <gp4/gp4.h>

// FUNCTION: GP4 0x005b8eb0
void __cdecl FUN_005b8eb0(gp4::Regs* r, uint32_t value) {
    r->eax = (r->eax & 0xffff0000u) | (value & 0xffu);
}
GP4_IMPL(0x005b8eb0, FUN_005b8eb0, "regs(eax:u32, arg0:u32) -> (eax); pop=4")
