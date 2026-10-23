#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws the five overlay elements of group 5 (element record 3, record edx = 4 down to 0) through the
// gate 0x0051d1d0, counting ecx down from 4 until it goes negative, then copies the word [0x007ad89e]
// (zero-extended, also left in edx) to the dword [0x008660c0]. Ends with eax = 0, ebx = 3, ebp = 5,
// ecx = -1; the flags are those of the final `dec ecx` with the carry the last gate call left.
// FUNCTION: GP4 0x00515cb4
void __cdecl FUN_00515cb4(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    uint32_t counter = 4u;

    for (;;) {
        c.ebx = 3u;
        c.ebp = 5u;
        c.edx = counter;
        c.eax = 0u;
        c.ecx = counter;
        gp4::call_regs(0x0051d1d0, c);
        const uint32_t before = counter;
        counter = before - 1u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::dec32(before, c.eflags));
        if (static_cast<int32_t>(counter) < 0) {
            break;
        }
    }

    const uint32_t word = GP4_GLOBAL(uint16_t, 0x007ad89e);
    GP4_GLOBAL(uint32_t, 0x008660c0) = word;

    r->eax = 0u;
    r->ebx = 3u;
    r->ecx = counter;
    r->edx = word;
    r->ebp = 5u;
    r->eflags = c.eflags;
}
GP4_IMPL(0x00515cb4, FUN_00515cb4, "regs() -> (eax, ebx, ecx, edx, ebp, cf, pf, af, zf, sf, of); globals=layout=gfx_0051d1df; gfields={0x007ad89e:u16}")
