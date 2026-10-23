#include <gp4/gp4.h>
#include <gp4/flags.h>

// FUNCTION: GP4 0x00410b3e
// ecx = index (0..5 select a byte, anything >= 6 asks for the sign mask), edx = the 6 source bytes.
// index < 6: eax = (byte & 0x7f) clamped to 0x50, flags of `cmp eax, 0x50`.
// index >= 6: eax = the six sign bits (byte 5 in bit 5 ... byte 0 in bit 0), +0x11 when nonzero;
// flags of the `and eax, 0x3f` (zero) or of the `add eax, 0x11`.
// ecx is pushed and popped, so it comes back unchanged for the hand-written callers.
void __cdecl FUN_00410b3e(gp4::Regs* r) {
    const int32_t index = static_cast<int32_t>(r->ecx);
    const uint8_t* bytes = reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(r->edx));
    uint32_t value;
    uint32_t flags;
    if (index < 6) {
        value = bytes[index] & 0x7fu;
        flags = gp4::flags::sub32(value, 0x50u);
        if (value > 0x50u) {
            value = 0x50u;
        }
    } else {
        uint32_t mask = bytes[5] >> 7;
        mask = (mask << 1) | (bytes[4] >> 7);
        mask = (mask << 1) | (bytes[3] >> 7);
        mask = (mask << 1) | (bytes[2] >> 7);
        mask = (mask << 1) | (bytes[1] >> 7);
        mask = (mask << 1) | (bytes[0] >> 7);
        flags = gp4::flags::logic32(mask);
        if (mask != 0u) {
            flags = gp4::flags::add32(mask, 0x11u);
            mask += 0x11u;
        }
        value = mask;
    }
    r->eax = value;
    r->eflags = gp4::flags::merge(r->eflags, flags);
}
GP4_IMPL(0x00410b3e, FUN_00410b3e, "regs(ecx:i32[0..12], edx:ptr[16]:bytes) -> (eax, cf, pf, af, zf, sf, of)")
