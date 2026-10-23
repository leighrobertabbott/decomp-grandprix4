#include <gp4/gp4.h>

// Case body of the state machine 0x00512311: "mov ax, 0x57; call 0x00531f9c; jmp 0x00512311".
// Sets the dispatcher command word (upper half of eax untouched), runs the command dispatcher
// 0x00531f9c with the registers as they are, then continues in the state-reset routine 0x00512311
// (a tail jump in the original, so its registers and flags are the result).
// FUNCTION: GP4 0x005124be
void __cdecl FUN_005124be(gp4::Regs* r) {
    r->eax = (r->eax & 0xffff0000u) | 0x57u;
    gp4::call_regs(0x00531f9c, *r);
    gp4::call_regs(0x00512311, *r);
}
GP4_IMPL(0x005124be, FUN_005124be, "regs(eax:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32; emu=skip:win32 PeekMessageA")
