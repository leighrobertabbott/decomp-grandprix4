#include <gp4/gp4.h>
#include <gp4/flags.h>

// Link-wait countdown: when the mode byte 0x007aafd3 is 0xff, decrements the byte 0x007aafda; at zero it runs the
// wait loop 0x0054a848, latches code 0x0c with 0x0054ac8b and polls with 0x0054a2c3. Otherwise only the flags of the
// last compare change (`cmp byte [0x7aafd3], 0xff` or `cmp byte [0x7aafda], 0`). Registers and flags come back as
// the last callee leaves them.
// FUNCTION: GP4 0x0054ad3c
void __cdecl FUN_0054ad3c(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    const uint32_t mode = GP4_GLOBAL(uint8_t, 0x007aafd3);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
    if (mode >= 0xffu) {
        const uint8_t counter = static_cast<uint8_t>(GP4_GLOBAL(uint8_t, 0x007aafda) - 1u);
        GP4_GLOBAL(uint8_t, 0x007aafda) = counter;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(counter, 0u));
        if (counter == 0u) {
            gp4::call_regs(0x0054a848, c);
            c.eax = (c.eax & 0xffffff00u) | 0x0cu;
            gp4::call_regs(0x0054ac8b, c);
            gp4::call_regs(0x0054a2c3, c);
        }
    }
    *r = c;
}
GP4_IMPL(0x0054ad3c, FUN_0054ad3c, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=state_0054b978+mode_007aafd3; gfields={0x007aafd3:u8{=0,0xff,0xff,0xff}, 0x007aafda:u8{=0,1,1,2}}; emu=skip:win32 PeekMessageA")
