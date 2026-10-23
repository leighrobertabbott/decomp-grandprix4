// lead v1 -> v3: replay-only budget replay_maxinsn=250000000 for the real states of c4+c5; generated cases keep the default budget
#include <gp4/gp4.h>

// FUNCTION: GP4 0x0040ce15
// Rebuilds the display/racing-line state with the alternate value [0x625a44] in [0x7ad8b8] (restored
// afterwards): 0x00412604, then 0x00440516 with the byte [0x7c2ea9] forced to 0x44 (restored), then
// 0x0043fc0c, 0x0043e253, 0x0043e488, 0x0043d4b1, 0x0043d6b4, 0x0043d5d8, and 0x00412604 again.
// pushal/popal restore every register; popal keeps the flags the last 0x00412604 left. The registers
// flow from one callee to the next (eax = [0x625a44] at the first call, its low byte replaced by the
// saved [0x7c2ea9] afterwards).
void __cdecl FUN_0040ce15(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    const uint32_t savedTarget = GP4_GLOBAL(uint32_t, 0x007ad8b8);
    c.eax = GP4_GLOBAL(uint32_t, 0x00625a44);
    GP4_GLOBAL(uint32_t, 0x007ad8b8) = c.eax;
    gp4::call_regs(0x00412604, c);

    const uint8_t savedByte = GP4_GLOBAL(uint8_t, 0x007c2ea9);
    c.eax = (c.eax & 0xffffff00u) | savedByte;
    GP4_GLOBAL(uint8_t, 0x007c2ea9) = 0x44;
    gp4::call_regs(0x00440516, c);
    GP4_GLOBAL(uint8_t, 0x007c2ea9) = savedByte;

    gp4::call_regs(0x0043fc0c, c);
    gp4::call_regs(0x0043e253, c);
    gp4::call_regs(0x0043e488, c);
    gp4::call_regs(0x0043d4b1, c);
    gp4::call_regs(0x0043d6b4, c);
    gp4::call_regs(0x0043d5d8, c);

    GP4_GLOBAL(uint32_t, 0x007ad8b8) = savedTarget;
    gp4::call_regs(0x00412604, c);

    r->eflags = (r->eflags & ~0x8d5u) | (c.eflags & 0x8d5u);
}
GP4_IMPL(0x0040ce15, FUN_0040ce15, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32; replay_maxinsn=250000000")
