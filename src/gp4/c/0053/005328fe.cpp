#include <gp4/gp4.h>
#include <gp4/flags.h>

// When the mode byte 0x007aafd3 is 0xff: clears the byte 0x007aafdf, sets the byte 0x007aafe0 to 0xff and
// runs the event latch 0x0054b0ea (a pushal/popal routine). Otherwise only the flags of
// `cmp byte [0x7aafd3], 0xff` change. Registers and flags come back as the callee leaves them.
// FUNCTION: GP4 0x005328fe
void __cdecl FUN_005328fe(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    const uint32_t mode = GP4_GLOBAL(uint8_t, 0x007aafd3);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
    if (mode == 0xffu) {
        GP4_GLOBAL(uint8_t, 0x007aafdf) = 0u;
        GP4_GLOBAL(uint8_t, 0x007aafe0) = 0xffu;
        gp4::call_regs(0x0054b0ea, c);
    }
    *r = c;
}
GP4_IMPL(0x005328fe, FUN_005328fe, "regs(eax:u32, edx:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=state_0054b978+mode_007aafd3; emu=skip:win32 PeekMessageA")
