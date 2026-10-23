#include <gp4/gp4.h>

// Loads eax / ecx / edx / esi from the four dwords 0x006278c0..0x006278cc and calls 0x0051fb25 with them; the six
// registers are pushed and popped around the call, so only eax survives. The only caller (0x0041d9eb) compares eax
// and overwrites the flags with `cmp eax, 0`, so the flags the callee leaves are not an output.
// FUNCTION: GP4 0x0041d96d
int32_t __cdecl FUN_0041d96d() {
    gp4::Regs call = {};
    call.eax = GP4_GLOBAL(uint32_t, 0x006278c0);
    call.ecx = GP4_GLOBAL(uint32_t, 0x006278c4);
    call.edx = GP4_GLOBAL(uint32_t, 0x006278c8);
    call.esi = GP4_GLOBAL(uint32_t, 0x006278cc);
    gp4::call_regs(0x0051fb25, call);
    return static_cast<int32_t>(call.eax);
}
GP4_IMPL(0x0041d96d, FUN_0041d96d, "cdecl() -> i32; globals=fuzz:i32")
