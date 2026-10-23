#include <gp4/gp4.h>

// FUNCTION: GP4 0x0051cb4b
// A bare `ret`: every register and flag comes back as the caller passed it (the caller 0x0051cac6
// goes on to read ebx, ecx, ebp and esi, its slot loop state, after the call).
void __cdecl FUN_0051cb4b(gp4::Regs* r) {
    (void)r;
}
GP4_IMPL(0x0051cb4b, FUN_0051cb4b, "regs(ebx:u32, ecx:u32, ebp:u32, esi:u32) -> (ebx, ecx, ebp, esi)")
