#include <gp4/gp4.h>
#include <gp4/flags.h>

// Twin of 0x00541e8a that latches the counter with 0x00541f02 instead of 0x00541eba: each round
// resets the clock (0x0054e615), runs the step 0x00541f14 and then polls (sound 0x005ae990,
// message pump 0x00509b50, clock 0x0054e628) until the clock reaches [0x00830af8]; it goes round again
// while [0x007a9780] is non-zero. One register block is threaded through the callees; the flags are
// those of the last `cmp dword [0x7a9780], 0`.
// FUNCTION: GP4 0x00541ed2
void __cdecl FUN_00541ed2(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x00541f02, c);
    for (;;) {
        gp4::call_regs(0x0054e615, c);
        gp4::call_regs(0x00541f14, c);
        do {
            gp4::call_regs(0x005ae990, c);
            gp4::call_regs(0x00509b50, c);
            gp4::call_regs(0x0054e628, c);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, GP4_GLOBAL(uint32_t, 0x00830af8)));
        } while (c.eax < GP4_GLOBAL(uint32_t, 0x00830af8));
        const uint32_t pending = GP4_GLOBAL(uint32_t, 0x007a9780);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(pending, 0u));
        if (pending == 0u) {
            break;
        }
    }
    *r = c;
}
GP4_IMPL(0x00541ed2, FUN_00541ed2, "regs(eax:u32, ebx:u32, esi:ptr[0x304]:bytes) -> (eax, ebx, ecx, edx, esi, edi, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=state_00541f51+timer_00838c4c; gfields={0x007a9784:u32{=0,1,2,3}}; emu=skip:win32 PeekMessageA")
