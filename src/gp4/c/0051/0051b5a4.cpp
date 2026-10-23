#include <gp4/gp4.h>

// FUNCTION: GP4 0x0051b5a4
// A bare `ret`: every register and flag comes back as the caller passed it (the caller 0x0051b5a5
// goes on to read ebx and ecx, its loop counter, after each call).
void __cdecl FUN_0051b5a4(gp4::Regs* r) {
    (void)r;
}
GP4_IMPL(0x0051b5a4, FUN_0051b5a4, "regs(ebx:u32, ecx:u32) -> (ebx, ecx)")
