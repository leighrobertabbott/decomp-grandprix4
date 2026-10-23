// lead v1 -> v3: replay-only budget replay_maxinsn=60000000 for the real states of c4+c5; generated cases keep the default budget
#include <gp4/gp4.h>

// pushal ... popal wrapper: runs 0x0043ff93 and then 0x0040563c with the dword at 0x00622434
// saved before and restored after. All registers come back from popal; only the flags of the
// last flag writer inside 0x0040563c escape.
// FUNCTION: GP4 0x0043e253
void __cdecl FUN_0043e253(gp4::Regs* r) {
    const uint32_t saved = GP4_GLOBAL(uint32_t, 0x00622434);

    gp4::Regs state = *r;
    state.st_in = 0;
    state.st_out = 0;
    gp4::call_regs(0x0043ff93, state);
    gp4::call_regs(0x0040563c, state);

    GP4_GLOBAL(uint32_t, 0x00622434) = saved;
    r->eflags = (r->eflags & ~0x8d5u) | (state.eflags & 0x8d5u);
}
GP4_IMPL(0x0043e253, FUN_0043e253, "regs(esi:u32) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32; replay_maxinsn=60000000")
