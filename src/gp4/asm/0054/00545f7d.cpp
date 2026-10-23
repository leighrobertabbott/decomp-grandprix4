#include <gp4/gp4.h>
#include <gp4/flags.h>

// Advances the cursor in esi by two (`add esi, 2; ret`). The flags are those of the add.
// FUNCTION: GP4 0x00545f7d
void __cdecl FUN_00545f7d(gp4::Regs* r) {
    const uint32_t before = r->esi;
    r->esi = before + 2u;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::add32(before, 2u));
}
GP4_IMPL(0x00545f7d, FUN_00545f7d, "regs(esi:u32) -> (esi, cf, pf, af, zf, sf, of)")
