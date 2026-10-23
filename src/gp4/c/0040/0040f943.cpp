#include <gp4/gp4.h>

static inline uint32_t parityFlag(uint32_t value) {
    uint32_t parity = value & 0xffu;
    parity ^= parity >> 4;
    parity ^= parity >> 2;
    parity ^= parity >> 1;
    return (parity & 1u) == 0u ? 0x04u : 0u;
}

// Flags of the 8-bit `cmp left, right`.
static inline uint32_t cmpFlags8(uint32_t left, uint32_t right) {
    const uint32_t result = (left - right) & 0xffu;
    return (left < right ? 0x001u : 0u)
        | parityFlag(result)
        | (((left ^ right ^ result) & 0x10u) != 0u ? 0x010u : 0u)
        | (result == 0u ? 0x040u : 0u)
        | ((result & 0x80u) != 0u ? 0x080u : 0u)
        | ((((left ^ right) & (left ^ result)) & 0x80u) != 0u ? 0x800u : 0u);
}

// pushal wrapper for one simulation step: runs 0x004437d6, then 0x0040fa3b unless the byte 0x00852d6a is set or the
// byte 0x0088f63a is 0x80, then 0x004362cd. popal restores every register; the flags are those of the final
// `cmp byte [0x007ab020], 2` (its `jne` falls through to the next instruction either way).
// FUNCTION: GP4 0x0040f943
void __cdecl FUN_0040f943(gp4::Regs* r) {
    gp4::Regs call = *r;
    call.st_in = 0;
    call.st_out = 0;
    gp4::call_regs(0x004437d6, call);
    if (GP4_GLOBAL(uint8_t, 0x00852d6a) == 0u && GP4_GLOBAL(uint8_t, 0x0088f63a) != 0x80u) {
        gp4::call_regs(0x0040fa3b, call);
    }
    gp4::call_regs(0x004362cd, call);
    r->eflags = (r->eflags & ~0x8d5u) | cmpFlags8(GP4_GLOBAL(uint8_t, 0x007ab020), 2u);
}
GP4_IMPL(0x0040f943, FUN_0040f943, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=cars_0040fa51")
