#include <gp4/gp4.h>

// `mov ax, 0x58 ; call 0x00531f9c ; jmp 0x00512311`: runs command 0x58 of the dispatcher 0x00531f9c, then
// continues in 0x00512311 (a registered start that returns to the caller). The registers and flags the
// dispatcher leaves carry into 0x00512311.
// FUNCTION: GP4 0x005123a4
void __cdecl FUN_005123a4(gp4::Regs* r) {
    r->eax = (r->eax & 0xffff0000u) | 0x58u;
    gp4::call_regs(0x00531f9c, *r);
    gp4::call_regs(0x00512311, *r);
}
GP4_IMPL(0x005123a4, FUN_005123a4, "regs(eax:u32, ecx:u32, esi:u32) -> (eax, ebx, ecx, esi, edi, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=menu_0084300a+mitems_0053ddbb+save_0053ddbb; emu=skip:win32 PeekMessageA")
