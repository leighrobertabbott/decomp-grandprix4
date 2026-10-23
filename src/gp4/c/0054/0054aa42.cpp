#include <gp4/gp4.h>
#include <gp4/flags.h>

// Link-state reset step. When the selector byte [0x007ab1a0] is 0xff: 0x0054ac8b runs with al = 7, then
// 0x0054a2c3, and 0x0054ab53 finishes with al = 0xff. Otherwise 0x0054ac8b runs with al = 8, then
// 0x0054a2c3, the selector is set to 0xff and 0x0054ab53 finishes with al = 0. Registers and flags come back
// as the last callee leaves them.
// FUNCTION: GP4 0x0054aa42
void __cdecl FUN_0054aa42(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint8_t selector = GP4_GLOBAL(uint8_t, 0x007ab1a0);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(selector, 0xffu));
    if (selector == 0xffu) {
        c.eax = (c.eax & 0xffffff00u) | 7u;
        gp4::call_regs(0x0054ac8b, c);
        gp4::call_regs(0x0054a2c3, c);
        c.eax = (c.eax & 0xffffff00u) | 0xffu;
    } else {
        c.eax = (c.eax & 0xffffff00u) | 8u;
        gp4::call_regs(0x0054ac8b, c);
        gp4::call_regs(0x0054a2c3, c);
        GP4_GLOBAL(uint8_t, 0x007ab1a0) = 0xffu;
        c.eax = (c.eax & 0xffffff00u) | 0u;
    }
    gp4::call_regs(0x0054ab53, c);
    *r = c;
}
GP4_IMPL(0x0054aa42, FUN_0054aa42, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=state_0054b978+mode_007aafd3; gfields={0x007ab1a0:u8{=0xff,0xff,0,1}}; emu=skip:win32 PeekMessageA")
