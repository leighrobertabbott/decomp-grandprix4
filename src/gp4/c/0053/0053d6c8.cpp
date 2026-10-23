#include <gp4/gp4.h>

// Front-end window reset: posts the window message 0x403 to the main window (0x00504bb0), posts 0x404 and
// clears two flag bytes (0x00549d12), then runs 0x0054eaf7 with eax = 0x80 (sets bit 0x40 in the byte +0x1f
// of the list nodes selected by the bits of eax). Finally sets the byte 0x0081e4fb to 0xff and the byte
// 0x0081e4fe to 0. Registers and flags come back as 0x0054eaf7 leaves them (the stores touch none).
// FUNCTION: GP4 0x0053d6c8
void __cdecl FUN_0053d6c8(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x00504bb0, c);
    gp4::call_regs(0x00549d12, c);
    c.eax = 0x80u;
    gp4::call_regs(0x0054eaf7, c);
    GP4_GLOBAL(uint8_t, 0x0081e4fb) = 0xffu;
    GP4_GLOBAL(uint8_t, 0x0081e4fe) = 0u;
    *r = c;
}
GP4_IMPL(0x0053d6c8, FUN_0053d6c8, "regs() -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_0054eaf7+links_0054eaf7; emu=skip:win32 PeekMessageA")
