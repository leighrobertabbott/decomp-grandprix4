#include <gp4/gp4.h>
#include <gp4/flags.h>

// One helper per call site so the compiler keeps both call addresses as written.
static __declspec(noinline) void WaitLatched(gp4::Regs& c) {
    gp4::call_regs(0x0054a848, c);
}
static __declspec(noinline) void WaitReleased(gp4::Regs& c) {
    gp4::call_regs(0x0054a86e, c);
}

// Waits for the event latch: when the byte 0x007ab1a0 is 0xff runs the wait loop 0x0054a848, else the wait
// loop 0x0054a86e; then compares the mode byte 0x007aafd3 with 0xff. Registers come back as the loop
// leaves them; the flags are those of the final `cmp byte [0x7aafd3], 0xff`.
// FUNCTION: GP4 0x0054a82b
void __cdecl FUN_0054a82b(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    const uint32_t select = GP4_GLOBAL(uint8_t, 0x007ab1a0);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(select, 0xffu));
    if (select == 0xffu) {
        WaitLatched(c);
    } else {
        WaitReleased(c);
    }
    const uint32_t mode = GP4_GLOBAL(uint8_t, 0x007aafd3);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
    *r = c;
}
GP4_IMPL(0x0054a82b, FUN_0054a82b, "regs(eax:u32, edx:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=state_0054b978+mode_007aafd3; emu=skip:win32 PeekMessageA")
