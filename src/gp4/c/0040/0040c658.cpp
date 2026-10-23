#include <gp4/gp4.h>

static inline uint32_t parityFlag8(uint32_t value) {
    uint32_t parity = value & 0xffu;
    parity ^= parity >> 4;
    parity ^= parity >> 2;
    parity ^= parity >> 1;
    return (parity & 1u) == 0u ? 4u : 0u;
}

// Flags left by `cmp byte, 0`: CF = OF = AF = 0, PF/ZF/SF from the byte.
static inline uint32_t cmpZeroFlags8(uint32_t value) {
    return parityFlag8(value)
        | ((value & 0xffu) == 0u ? 0x40u : 0u)
        | ((value & 0x80u) != 0u ? 0x80u : 0u);
}

// FUNCTION: GP4 0x0040c658
// Gate byte 0x006f299d: when non-zero this is a plain return (flags of the cmp). Otherwise pushal ... popal
// around the per-frame updates 0x0040c1d6, 0x0040c490, 0x0040c566 and 0x0051f809 (CF = 1 when byte
// 0x88fdd7 is 0xff), which in that case also runs 0x0051f391. Every register is restored; the flags
// are those the last callee left.
void __cdecl FUN_0040c658(gp4::Regs* r) {
    const uint32_t disabled = GP4_GLOBAL(uint8_t, 0x006f299d);
    r->eflags = (r->eflags & ~0x8d5u) | cmpZeroFlags8(disabled);
    if (disabled != 0u) {
        return;
    }

    gp4::Regs saved = *r;
    gp4::Regs call = *r;
    call.st_in = 0;
    call.st_out = 0;
    gp4::call_regs(0x0040c1d6, call);
    gp4::call_regs(0x0040c490, call);
    gp4::call_regs(0x0040c566, call);
    gp4::call_regs(0x0051f809, call);
    if ((call.eflags & 1u) != 0u) {
        gp4::call_regs(0x0051f391, call);
    }

    saved.eflags = (saved.eflags & ~0x8d5u) | (call.eflags & 0x8d5u);
    *r = saved;
}
GP4_IMPL(0x0040c658, FUN_0040c658, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=state_0066d8c0+map_0040c43b+ring_0040c0ae+state_0040bec7+state_0040bce6+state_0040c490+tab_00622590+map_0062aca4; gfields={0x006f299d:u8{=0,0,0,1}, 0x0088fdd7:u8{=0xff,0xff,0,1}, 0x00852d8c:u16{=0,0,0,1}, 0x00a51fd0:ptr[0x40500]:{0x8c:u32{=0}}}")
