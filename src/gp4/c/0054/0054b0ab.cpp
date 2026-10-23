#include <gp4/gp4.h>
#include <gp4/flags.h>

// Event wait loop: while the mode byte 0x007aafd3 is 0xff and the bytes 0x007aafe0 / 0x007aafe1 differ
// (0x0054b0c8 sets CF), latches the event with 0x0054ac83 and pumps messages with 0x0054a2c3. Registers
// come back as the last callee leaves them; the flags are those of the exit test (`cmp byte [0x7aafd3],
// 0xff` or the 0x0054b0c8 comparison).
// FUNCTION: GP4 0x0054b0ab
void __cdecl FUN_0054b0ab(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    for (;;) {
        const uint32_t mode = GP4_GLOBAL(uint8_t, 0x007aafd3);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
        if (mode < 0xffu) {
            break;
        }
        gp4::call_regs(0x0054b0c8, c);
        if ((c.eflags & gp4::flags::CF) == 0u) {
            break;
        }
        gp4::call_regs(0x0054ac83, c);
        gp4::call_regs(0x0054a2c3, c);
    }
    *r = c;
}
GP4_IMPL(0x0054b0ab, FUN_0054b0ab, "regs(eax:u32, edx:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=state_0054b978+mode_007aafd3; emu=skip:win32 PeekMessageA")
