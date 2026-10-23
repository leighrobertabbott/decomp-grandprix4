#include <gp4/gp4.h>
#include <gp4/flags.h>

// Writes the low nibble of al as one upper-case hex digit at edi and advances edi (`stosb`, direction
// flag clear); eax is restored. The flags are those of `cmp al, 0x39` for a digit 0-9, or of the
// `add al, 7` that turns 0x3a..0x3f into 'A'..'F'.
// FUNCTION: GP4 0x00546285
void __cdecl FUN_00546285(gp4::Regs* r) {
    uint32_t digit = (r->eax & 0x0fu) + 0x30u;
    uint32_t arith = gp4::flags::sub8(digit, 0x39u);
    if (digit > 0x39u) {
        arith = gp4::flags::add8(digit, 7u);
        digit = (digit + 7u) & 0xffu;
    }
    *reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(r->edi)) = static_cast<uint8_t>(digit);
    r->edi = r->edi + 1u;
    r->eflags = gp4::flags::merge(r->eflags, arith);
}
GP4_IMPL(0x00546285, FUN_00546285, "regs(eax:u32, edi:ptr[0x40]:bytes) -> (edi, cf, pf, af, zf, sf, of)")
