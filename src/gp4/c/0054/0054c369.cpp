#include <gp4/gp4.h>

// Resets a small state block: byte [0x008339ac] = 0, byte [0x008339ae] = 1, dword [0x008339b0] = 0.
// ecx, esi and edi are saved and restored around it, so every register and flag stays as it was.
// FUNCTION: GP4 0x0054c369
void __cdecl FUN_0054c369(gp4::Regs*) {
    GP4_GLOBAL(uint8_t, 0x008339ac) = 0u;
    GP4_GLOBAL(uint8_t, 0x008339ae) = 1u;
    GP4_GLOBAL(uint32_t, 0x008339b0) = 0u;
}
GP4_IMPL(0x0054c369, FUN_0054c369, "regs() -> ()")
