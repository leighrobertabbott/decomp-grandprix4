// lead v2 -> v4: replay-only budget replay_maxinsn=60000000 for the real states of c4+c5; generated cases keep the default budget
#include <gp4/gp4.h>

// pushal wrapper: 0x0043e253 (which itself restores the registers and the dword at 0x622434), then the
// 0x00440474 ring update. popal restores every register but not the flags, which are those
// 0x00440474 leaves.
// FUNCTION: GP4 0x0040ce6e
void __cdecl FUN_0040ce6e(gp4::Regs* r) {
    gp4::Regs call = *r;
    gp4::call_regs(0x0043e253, call);
    gp4::call_regs(0x00440474, call);
    r->eflags = (r->eflags & ~0x8d5u) | (call.eflags & 0x8d5u);
}
GP4_IMPL(0x0040ce6e, FUN_0040ce6e, "regs() -> (cf, pf, af, zf, sf, of); globals=layout=ring_0043ec1a; replay_maxinsn=60000000")
