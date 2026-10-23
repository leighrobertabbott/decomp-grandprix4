#include <gp4/gp4.h>

// Colour-ramp setup: with the index ebx, 0x00554c52 derives the two vectors from the paired
// byte table at 0x00875928 and stores the shading vector word triple at 0x00871ca8; 0x0050aa00 turns
// that triple (edx points to it) into two packed angle bytes, the low byte is kept in [0x00874a32];
// the triple is then loaded as a packed value into 0x00554db8, whose brightness byte is stored to
// [0x00933ab2] and returned in eax. The other pushed registers (ebx, ecx, edx, ebp, esi, edi) are
// restored; the flags are those of the final call.
// FUNCTION: GP4 0x00554e35
void __cdecl FUN_00554e35(gp4::Regs* r) {
    gp4::Regs c = *r;
    gp4::call_regs(0x00554c52, c);

    c.edx = 0x00871ca8u;
    gp4::call_regs(0x0050aa00, c);
    GP4_GLOBAL(uint8_t, 0x00874a32) = static_cast<uint8_t>(c.eax);

    c.eax = GP4_GLOBAL(uint32_t, 0x00871ca8);
    gp4::call_regs(0x00554db8, c);
    GP4_GLOBAL(uint8_t, 0x00933ab2) = static_cast<uint8_t>(c.eax);

    r->eax = c.eax;
    r->eflags = c.eflags;
}
GP4_IMPL(0x00554e35, FUN_00554e35, "regs(ebx:u32[0..15]) -> (eax, cf, pf, af, zf, sf, of); globals=fuzz:i32")
