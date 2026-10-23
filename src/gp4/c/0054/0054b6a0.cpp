#include <gp4/gp4.h>
#include <gp4/flags.h>

// Copies the byte [0x007a93c8] to [0x007a97b2], loads al = 0x16, latches it with 0x0054ac8b, runs the
// wait-for-reply loop 0x0054a2c3 (polls the message pump), then compares the byte [0x007aafd3] with
// 0xff. Registers come back as 0x0054a2c3 leaves them; the flags are those of the final compare.
// FUNCTION: GP4 0x0054b6a0
void __cdecl FUN_0054b6a0(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    GP4_GLOBAL(uint8_t, 0x007a97b2) = GP4_GLOBAL(uint8_t, 0x007a93c8);
    c.eax = (c.eax & 0xffffff00u) | 0x16u;
    gp4::call_regs(0x0054ac8b, c);
    gp4::call_regs(0x0054a2c3, c);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(GP4_GLOBAL(uint8_t, 0x007aafd3), 0xffu));
    *r = c;
}
GP4_IMPL(0x0054b6a0, FUN_0054b6a0, "regs(eax:u32, edx:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=state_0054b978+mode_007aafd3; emu=skip:win32 PeekMessageA")
