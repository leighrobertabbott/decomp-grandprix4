#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws the three detail-dependent 2-D overlay elements of group 9 (ebp = 9, element record ebx = 6)
// through the overlay gate 0x0051d1d0, records edx = 2, 1, 0 in that order. The frame (eax) of each
// is 1 when the signed detail word [0x00852df0] is greater than 0, 1 and 2 respectively, else 0.
// ebx = 6 and ebp = 9 are left set, eax / edx hold the last call's inputs (frame, 0) and the flags are
// those the last gate call leaves (ecx, esi, edi are untouched).
// FUNCTION: GP4 0x00515b66
void __cdecl FUN_00515b66(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.ebx = 6u;
    c.ebp = 9u;

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub16(GP4_GLOBAL(uint16_t, 0x00852df0), 0u));
    c.eax = (static_cast<int16_t>(GP4_GLOBAL(uint16_t, 0x00852df0)) > 0) ? 1u : 0u;
    c.edx = 2u;
    gp4::call_regs(0x0051d1d0, c);

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub16(GP4_GLOBAL(uint16_t, 0x00852df0), 1u));
    c.eax = (static_cast<int16_t>(GP4_GLOBAL(uint16_t, 0x00852df0)) > 1) ? 1u : 0u;
    c.edx = 1u;
    gp4::call_regs(0x0051d1d0, c);

    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub16(GP4_GLOBAL(uint16_t, 0x00852df0), 2u));
    c.eax = (static_cast<int16_t>(GP4_GLOBAL(uint16_t, 0x00852df0)) > 2) ? 1u : 0u;
    c.edx = 0u;
    gp4::call_regs(0x0051d1d0, c);

    *r = c;
}
GP4_IMPL(0x00515b66, FUN_00515b66, "regs() -> (eax, ebx, edx, ebp, cf, pf, af, zf, sf, of); globals=layout=gfx_0051d1df; gfields={0x00852df0:u16{0,1,2,3,0xffff}}")
