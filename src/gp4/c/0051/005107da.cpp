#include <gp4/gp4.h>
#include <gp4/flags.h>

// pushal/popal register routine: snapshots the car selected by [0xa69878] into the 0xa69878.. parameter block.
// 0x5106f6 gives the car record (esi; table 0x66fef0, index clamped). Byte +0x7c goes to [0xa698a8] and
// (& 0x3f) - 1 to [0xa698a4]; 0x408ff6's ax/cx/dx to the words 0x876f14/16/18; 0x4045d3's eax/edx >> 5 (sar)
// to [0xa69878]/[0xa69880]; 0x402f8a's edx >> 5, eax, ecx to [0xa6987c]/[0xa69884]/[0xa6988c]; 0x408fa2's eax
// to [0xa69888]; bit 7 of +0x7a clear -> [0xa69890] = 1 (else 0); dword +0x40 to [0xa69894]; 0x409a47's low word
// to [0x8660b0]; byte +0x73 to [0x8660a8]; 0x422277's eax to [0xa69898]. 0x41ae0e's eax (less 0xaf0 when the
// signed byte +0x72 is below 2) - 0x180a goes to [0x88ff1c]; bit k of [0xa6989c] is set when word +0x62 - 0x180a
// >= the signed dword [0x88ff1c + 4k], k < 5. 0x510778 (eax = the previous [0xa69878]) to [0xa698a0], 0x4082e2
// and 0x4082f7 for edx = 0..3 (eax = 0) to [0xa698ac..b8] and [0xa698bc..c8]; 0x51af69 runs with [0x679d2c]
// = the car (restored after); bit 5 of +0x7a clear -> [0xa698cc] = 1 (else 0). The flags are those of that
// final `test byte [esi + 0x7a], 0x20`.

// The original loads this byte into eax and overwrites it at once (`movzx eax, byte [0xa6e21c]; pop esi;
// pop eax`); kept as an out-of-line read so the load stays.
static __declspec(noinline) uint32_t LoadByte(const uint8_t* p) {
    return *p;
}

// FUNCTION: GP4 0x005107da
void __cdecl FUN_005107da(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint32_t index = GP4_GLOBAL(uint32_t, 0x00a69878);
    c.ecx = index;
    gp4::call_regs(0x005106f6, c);
    const uint32_t car = c.esi;

    c.eax = GP4_FIELD(uint8_t, car, 0x7c);
    GP4_GLOBAL(uint32_t, 0x00a698a8) = c.eax;
    c.eax = (c.eax & 0x3fu) - 1u;
    GP4_GLOBAL(uint32_t, 0x00a698a4) = c.eax;

    c.edi = GP4_FIELD(uint32_t, car, 0x1c);
    gp4::call_regs(0x00408ff6, c);
    GP4_GLOBAL(uint16_t, 0x00876f14) = static_cast<uint16_t>(c.eax);
    GP4_GLOBAL(uint16_t, 0x00876f16) = static_cast<uint16_t>(c.ecx);
    GP4_GLOBAL(uint16_t, 0x00876f18) = static_cast<uint16_t>(c.edx);

    gp4::call_regs(0x004045d3, c);
    c.eax = static_cast<uint32_t>(static_cast<int32_t>(c.eax) >> 5);
    GP4_GLOBAL(uint32_t, 0x00a69878) = c.eax;
    c.edx = static_cast<uint32_t>(static_cast<int32_t>(c.edx) >> 5);
    GP4_GLOBAL(uint32_t, 0x00a69880) = c.edx;

    gp4::call_regs(0x00402f8a, c);
    c.edx = static_cast<uint32_t>(static_cast<int32_t>(c.edx) >> 5);
    GP4_GLOBAL(uint32_t, 0x00a6987c) = c.edx;
    GP4_GLOBAL(uint32_t, 0x00a69884) = c.eax;
    GP4_GLOBAL(uint32_t, 0x00a6988c) = c.ecx;

    gp4::call_regs(0x00408fa2, c);
    GP4_GLOBAL(uint32_t, 0x00a69888) = c.eax;

    c.eax = ((GP4_FIELD(uint8_t, c.esi, 0x7a) & 0x80u) == 0u) ? 1u : 0u;
    GP4_GLOBAL(uint32_t, 0x00a69890) = c.eax;
    c.eax = GP4_FIELD(uint32_t, c.esi, 0x40);
    GP4_GLOBAL(uint32_t, 0x00a69894) = c.eax;
    c.eax = LoadByte(&GP4_GLOBAL(uint8_t, 0x00a6e21c));

    c.esi = car;     // pop esi
    c.eax = index;   // pop eax
    gp4::call_regs(0x00409a47, c);
    c.eax &= 0xffffu;
    GP4_GLOBAL(uint32_t, 0x008660b0) = c.eax;
    c.eax = GP4_FIELD(uint8_t, c.esi, 0x73);
    GP4_GLOBAL(uint32_t, 0x008660a8) = c.eax;

    c.esi = car;
    gp4::call_regs(0x00422277, c);
    GP4_GLOBAL(uint32_t, 0x00a69898) = c.eax;

    c.esi = car;
    gp4::call_regs(0x0041ae0e, c);
    if (GP4_FIELD(int8_t, c.esi, 0x72) < 2) {
        c.eax -= 0xaf0u;
    }
    c.eax -= 0x180au;
    GP4_GLOBAL(uint32_t, 0x0088ff1c) = c.eax;

    c.esi = static_cast<uint32_t>(GP4_FIELD(uint16_t, c.esi, 0x62)) - 0x180au;
    uint32_t mask = 0u;
    for (uint32_t k = 0u; k != 5u; ++k) {
        if (static_cast<int32_t>(c.esi) >= GP4_ARRAY(const int32_t, 0x0088ff1c)[k]) {
            mask |= 1u << k;
        }
    }
    GP4_GLOBAL(uint32_t, 0x00a6989c) = mask;
    c.edx = 5u;

    c.esi = car;     // pop esi
    c.eax = index;   // pop eax
    gp4::call_regs(0x00510778, c);
    GP4_GLOBAL(uint32_t, 0x00a698a0) = c.eax;

    for (uint32_t k = 0u; k != 4u; ++k) {
        c.edx = k;
        c.eax = 0u;
        gp4::call_regs(0x004082e2, c);
        GP4_ARRAY(uint32_t, 0x00a698ac)[k] = c.eax;
    }
    for (uint32_t k = 0u; k != 4u; ++k) {
        c.edx = k;
        c.eax = 0u;
        gp4::call_regs(0x004082f7, c);
        GP4_ARRAY(uint32_t, 0x00a698bc)[k] = c.eax;
    }

    const uint32_t kept = c.esi;
    const uint32_t selected = GP4_GLOBAL(uint32_t, 0x00679d2c);
    GP4_GLOBAL(uint32_t, 0x00679d2c) = c.esi;
    gp4::call_regs(0x0051af69, c);
    GP4_GLOBAL(uint32_t, 0x00679d2c) = selected;
    c.esi = kept;

    const uint32_t bit = GP4_FIELD(uint8_t, c.esi, 0x7a) & 0x20u;
    GP4_GLOBAL(uint32_t, 0x00a698cc) = (bit == 0u) ? 1u : 0u;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(bit));
}
GP4_IMPL(0x005107da, FUN_005107da, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=carbg_0066fef0+state_00418d9a+arr_00510778; gfields={0x00a69878:u32[0..255], 0x006700f2*22/0x41c:u8[0..21], 0x0088ff20*4/4:i32[-0x2000..0x10000], 0x00601314:i32, 0x00601324:i32, 0x006013ac:i32, 0x00602964*22/1:u8, 0x006033fc:i32, 0x00603468:i32, 0x00603568:i32, 0x006039d4:i32, 0x0062246d*3/4:i32, 0x0062ee80*2/4:i32, 0x00679be4:i32, 0x006f2c08*2/2:u16, 0x00891510:u16, 0x007c28bc*242/2:u16, 0x0095416a:u8{=0,1,1,2}, 0x00954180*2/2:u16}")
