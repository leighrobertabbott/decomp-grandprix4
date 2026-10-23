// lead v2 -> v4: replay-only budget replay_maxinsn=80000000 for the real states of c4+c5; generated cases keep the default budget
#include <gp4/gp4.h>

// pushal; call 0x0043f1b7; call 0x0043f636; call 0x0043f987; call 0x0043fb76; call 0x0043fd0f;
// popal; ret
// Each callee sees the registers and flags the previous one left (0x0043fd0f reads the flags);
// popal then restores every general register to its entry value but leaves the flags of the last
// callee's last flag writer.
// FUNCTION: GP4 0x0043fc0c
void __cdecl FUN_0043fc0c(gp4::Regs* r) {
    const uint32_t eax = r->eax;
    const uint32_t ebx = r->ebx;
    const uint32_t ecx = r->ecx;
    const uint32_t edx = r->edx;
    const uint32_t esi = r->esi;
    const uint32_t edi = r->edi;
    const uint32_t ebp = r->ebp;

    gp4::call_regs(0x0043f1b7, *r);
    gp4::call_regs(0x0043f636, *r);
    gp4::call_regs(0x0043f987, *r);
    gp4::call_regs(0x0043fb76, *r);
    gp4::call_regs(0x0043fd0f, *r);

    r->eax = eax;
    r->ebx = ebx;
    r->ecx = ecx;
    r->edx = edx;
    r->esi = esi;
    r->edi = edi;
    r->ebp = ebp;
}
GP4_IMPL(0x0043fc0c, FUN_0043fc0c, "regs() -> (cf, pf, af, zf, sf, of); globals=layout=state_0043fcc9+ring_0043f40d; replay_maxinsn=80000000")
