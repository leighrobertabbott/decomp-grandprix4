#include <gp4/gp4.h>

// `mov ax, 0xb ; call 0x00531f9c ; jmp 0x005118b5`: runs command 0xb of the dispatcher 0x00531f9c, then
// continues in 0x005118b5 (a registered start that returns to the caller). The registers and flags the
// dispatcher leaves carry into 0x005118b5.
// FUNCTION: GP4 0x00511974
void __cdecl FUN_00511974(gp4::Regs* r) {
    r->eax = (r->eax & 0xffff0000u) | 0xbu;
    gp4::call_regs(0x00531f9c, *r);
    gp4::call_regs(0x005118b5, *r);
}
GP4_IMPL(0x00511974, FUN_00511974, "regs(eax:u32, ecx:u32) -> (eax, ecx, cf, pf, af, zf, sf, of); globals=fuzz:i32; emu=skip:win32 PeekMessageA")
