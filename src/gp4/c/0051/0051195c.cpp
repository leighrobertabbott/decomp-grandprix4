#include <gp4/gp4.h>

// Raises the flag byte [0x007c2ea5] around the dialog loop 0x00513b74 (command 8 of the dispatcher
// 0x00531f9c, repeated until it returns a code above 6), clears it, then continues in 0x005118b5 (a
// registered start that returns to the caller). The registers and flags each routine leaves carry into the
// next.
// FUNCTION: GP4 0x0051195c
void __cdecl FUN_0051195c(gp4::Regs* r) {
    GP4_GLOBAL(uint8_t, 0x007c2ea5) = 0xffu;
    gp4::call_regs(0x00513b74, *r);
    GP4_GLOBAL(uint8_t, 0x007c2ea5) = 0u;
    gp4::call_regs(0x005118b5, *r);
}
GP4_IMPL(0x0051195c, FUN_0051195c, "regs(eax:u32, ecx:u32) -> (eax, ecx, cf, pf, af, zf, sf, of); globals=fuzz:i32; emu=skip:win32 PeekMessageA")
