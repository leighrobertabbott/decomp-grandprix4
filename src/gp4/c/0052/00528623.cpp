#include <gp4/gp4.h>
#include <gp4/flags.h>

// Link-session start-up helper: when the byte [0x007aafd3] is zero, pushal-wrapped runs 0x005047a0 (stdcall,
// eax as its argument; popal restores every register), then the session poll 0x0054aff0 and the input
// reset 0x0053c374 with the registers threaded through. Otherwise only the flags of `cmp byte, 0` change.
// FUNCTION: GP4 0x00528623
void __cdecl FUN_00528623(gp4::Regs* r) {
    const uint32_t mode = GP4_GLOBAL(uint8_t, 0x007aafd3);
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(mode, 0u));
    if (mode != 0u) {
        return;
    }

    gp4::stdcall_<0x005047a0, uint32_t>(r->eax);

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x0054aff0, c);
    gp4::call_regs(0x0053c374, c);
    *r = c;
}
GP4_IMPL(0x00528623, FUN_00528623, "regs(eax:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=mode_007aafd3")
