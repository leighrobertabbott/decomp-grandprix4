// lead v3 -> v4: replay-only budget replay_maxinsn=10000000 for the real states of c4+c5; generated cases keep the default budget
#include <gp4/gp4.h>

// Session_Start: pushal; reset the session state; popal; ret.
// Every callee is hand-written and shares one register block (each sees what the previous one
// left, as in the original). popal restores every general register to its entry value; the flags
// stay those of the last flag writer, 0x004247e5's result.
// The original cannot run on invented inputs (0x0040dfb8 walks the whole race state): the check
// rests on real captured states (replay c4); only 1 state is derived for it.
// FUNCTION: GP4 0x004084e4
void __cdecl Session_Start(gp4::Regs* r) {
    gp4::Regs c = *r;

    GP4_GLOBAL(uint8_t, 0x0066d87f) = 0;
    GP4_GLOBAL(uint32_t, 0x00622588) = 0xffffffffu;
    gp4::call_regs(0x004340bd, c);
    gp4::call_regs(0x004340d3, c);
    gp4::call_regs(0x004340f0, c);
    gp4::call_regs(0x004422b9, c);
    gp4::call_regs(0x0040dfb8, c);
    if (GP4_GLOBAL(uint8_t, 0x007aafd4) != 0) {
        GP4_GLOBAL(uint8_t, 0x007c2e91) = 0;
        gp4::call_regs(0x0044530e, c);
        if (GP4_GLOBAL(uint8_t, 0x007aafd8) == 0xff) {
            GP4_GLOBAL(uint8_t, 0x007c2e91) = 0xff;
        }
    }
    GP4_GLOBAL(uint8_t, 0x0095404e) = 0xff;
    gp4::call_regs(0x0040fa3b, c);
    gp4::call_regs(0x0044334d, c);
    GP4_GLOBAL(uint32_t, 0x0063b830) = 0;
    GP4_GLOBAL(uint32_t, 0x0063b840) = 0;
    GP4_GLOBAL(uint32_t, 0x00602a94) = 1;
    GP4_GLOBAL(uint8_t, 0x0063b860) = 0;
    GP4_GLOBAL(uint8_t, 0x007a8dfe) = 0xff;
    gp4::call_regs(0x004247e5, c);
    GP4_GLOBAL(uint8_t, 0x0063b85c) = 0;

    r->eflags = (r->eflags & ~0x8d5u) | (c.eflags & 0x8d5u);
}
GP4_IMPL(0x004084e4, Session_Start, "regs(eax:u32) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32; replay_maxinsn=10000000")
