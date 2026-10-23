#include <gp4/gp4.h>
#include <gp4/flags.h>

// `test dword [0x5517c9], -1 ; je ret ; mov eax, [0x5517c9] ; ret`: loads the dword at 0x005517c9 into eax
// when it is nonzero. The flags are those of the test.
// FUNCTION: GP4 0x005517cd
void __cdecl FUN_005517cd(gp4::Regs* r) {
    const uint32_t v = GP4_GLOBAL(uint32_t, 0x005517c9);
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic32(v));
    if (v != 0u) {
        r->eax = v;
    }
}
GP4_IMPL(0x005517cd, FUN_005517cd, "regs(eax:u32) -> (eax, cf, pf, af, zf, sf, of)")
