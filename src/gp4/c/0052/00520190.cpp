#include <gp4/gp4.h>
#include <gp4/flags.h>

// Publishes bit 8 of the option word [0x0066d8b4] as 0/1 in the dword [0x00a69878], then runs
// 0x00499f70 (which turns that dword into the byte flag 0x00a562ef) inside pushal/popal. Every
// register comes back as the caller had it; popal does not restore the flags, so those are the ones
// the routine leaves, starting from those of `test word [0x66d8b4], 0x100`.
// FUNCTION: GP4 0x00520190
void __cdecl FUN_00520190(gp4::Regs* r) {
    const uint16_t options = GP4_GLOBAL(uint16_t, 0x0066d8b4);
    GP4_GLOBAL(uint32_t, 0x00a69878) = (options & 0x100u) != 0u ? 1u : 0u;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic16(static_cast<uint16_t>(options & 0x100u)));
    gp4::call_regs(0x00499f70, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00520190, FUN_00520190, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32")
