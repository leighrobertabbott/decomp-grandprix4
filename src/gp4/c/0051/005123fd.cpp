#include <gp4/gp4.h>

// Case body of the state machine 0x00512311: `call 0x00513b74 ; jmp 0x00512311`. Runs 0x00513b74
// with the registers as they are, then continues in the state-reset routine 0x00512311 (a tail jump
// in the original, so its registers and flags are the result).
// FUNCTION: GP4 0x005123fd
void __cdecl FUN_005123fd(gp4::Regs* r) {
    gp4::call_regs(0x00513b74, *r);
    gp4::call_regs(0x00512311, *r);
}
GP4_IMPL(0x005123fd, FUN_005123fd, "regs() -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32; emu=skip:win32 PeekMessageA")
