#include <gp4/gp4.h>
#include <gp4/flags.h>

// Link-session wait loop: while the byte [0x007aafd3] is 0xff, runs the session poll 0x0054a894 and the
// receive pass 0x0054a2c3 (which reaches the message pump, PeekMessageA), until the byte [0x007aafdf] is 0xff.
// One register block is threaded through the calls; the flags are those of the last `cmp` executed.
// FUNCTION: GP4 0x0052865a
void __cdecl FUN_0052865a(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    for (;;) {
        const uint8_t mode = GP4_GLOBAL(uint8_t, 0x007aafd3);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
        if (mode != 0xffu) {
            break;
        }
        gp4::call_regs(0x0054a894, c);
        gp4::call_regs(0x0054a2c3, c);
        const uint8_t done = GP4_GLOBAL(uint8_t, 0x007aafdf);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(done, 0xffu));
        if (done == 0xffu) {
            break;
        }
    }
    *r = c;
}
GP4_IMPL(0x0052865a, FUN_0052865a, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=mode_007aafd3; gfields={0x007aafdf:u8{=0xff,0,1}}; emu=skip:win32 PeekMessageA")
