#include <gp4/gp4.h>
#include <gp4/flags.h>

// `inc esi ; lodsb ; mov [0x831557], al ; ret`: skips one byte of the cursor in esi, reads the next byte
// into al (and the byte global 0x00831557) and leaves esi two bytes further on. The flags are those
// of `inc esi` (CF kept from the caller).
// FUNCTION: GP4 0x00546038
void __cdecl FUN_00546038(gp4::Regs* r) {
    const uint32_t esi = r->esi;
    const uint32_t arith = gp4::flags::inc32(esi, r->eflags);
    const uint8_t b = *reinterpret_cast<const uint8_t*>(esi + 1u);
    GP4_GLOBAL(uint8_t, 0x00831557) = b;
    r->eax = (r->eax & 0xffffff00u) | b;
    r->esi = esi + 2u;
    r->eflags = gp4::flags::merge(r->eflags, arith);
}
GP4_IMPL(0x00546038, FUN_00546038, "regs(eax:u32, esi:ptr[0x40]:bytes, cf:u32[0..1]) -> (eax, esi, cf, pf, af, zf, sf, of)")
