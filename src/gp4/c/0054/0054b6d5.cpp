#include <gp4/gp4.h>
#include <gp4/flags.h>

// Sends the 0x30-byte front-end block at 0x0081e504: ebx = the buffer, ecx = 0x30, al is chosen by 0x0054b6ff and
// 0x0054b10c sends the packet with type dl = 0x1a (it polls the message pump). Unless the byte [0x007ab1a0] is 0xff
// the byte [0x00826d45] is cleared afterwards. Registers and flags come back as 0x0054b10c leaves them, or as the
// final `cmp byte [0x7ab1a0], 0xff` sets them.
// FUNCTION: GP4 0x0054b6d5
void __cdecl FUN_0054b6d5(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.ebx = 0x0081e504u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.ebx, 0u));
    c.ecx = 0x30u;
    gp4::call_regs(0x0054b6ff, c);
    c.edx = (c.edx & 0xffffff00u) | 0x1au;
    gp4::call_regs(0x0054b10c, c);
    const uint32_t selector = GP4_GLOBAL(uint8_t, 0x007ab1a0);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(selector, 0xffu));
    if (selector != 0xffu) {
        GP4_GLOBAL(uint8_t, 0x00826d45) = 0u;
    }
    *r = c;
}
GP4_IMPL(0x0054b6d5, FUN_0054b6d5, "regs(eax:u32, edx:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32; emu=skip:win32 PeekMessageA")
