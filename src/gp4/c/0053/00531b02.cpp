#include <gp4/gp4.h>

// FUNCTION: GP4 0x00531b02
// A bare `ret`: every register and flag comes back as the caller passed it (the callers
// 0x0054a225, 0x0054cc96 and 0x0054cce5 go on to store or index with ebx, ecx and edx).
void __cdecl FUN_00531b02(gp4::Regs* r) {
    (void)r;
}
GP4_IMPL(0x00531b02, FUN_00531b02, "regs(ebx:u32, ecx:u32, edx:u32) -> (ebx, ecx, edx)")
