#include <gp4/gp4.h>
#include <gp4/flags.h>

// Parser helper: skips spaces and tabs (0x0054c53f), then if the next character is '=' skips it and the
// whitespace after it and returns with CF clear; otherwise returns with CF set (stc keeps the other flags of
// `cmp byte [esi], 0x3d`).
// FUNCTION: GP4 0x0054c54d
void __cdecl FUN_0054c54d(gp4::Regs* r) {
    gp4::call_regs(0x0054c53f, *r);
    const uint8_t ch = GP4_FIELD(uint8_t, r->esi, 0);
    if (ch == 0x3du) {
        r->esi += 1u;
        gp4::call_regs(0x0054c53f, *r);
        r->eflags &= ~static_cast<uint32_t>(gp4::flags::CF);
    } else {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(ch, 0x3du));
        r->eflags |= static_cast<uint32_t>(gp4::flags::CF);
    }
}
GP4_IMPL(0x0054c54d, FUN_0054c54d, "regs(esi:ptr[0x40]:u8{0x20,0x09,0x3d,0x41,0x3d,0x20}) -> (esi, cf, pf, af, zf, sf, of)")
