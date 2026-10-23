#include <gp4/gp4.h>
#include <gp4/flags.h>

// Flags of `adc a, b` with the incoming carry.
static inline uint32_t adcFlags32(uint32_t a, uint32_t b, uint32_t carryIn) {
    const uint32_t r = a + b + carryIn;
    const uint64_t wide = static_cast<uint64_t>(a) + b + carryIn;
    return ((wide >> 32) != 0u ? gp4::flags::CF : 0u)
         | gp4::flags::szp(r, 32)
         | (((a ^ b ^ r) & 0x10u) != 0u ? gp4::flags::AF : 0u)
         | ((~(a ^ b) & (a ^ r) & 0x80000000u) != 0u ? gp4::flags::OF : 0u);
}

// Length of the vector (DAT_009630b4, DAT_009630b8, DAT_009630bc): the 64-bit sum of the three signed
// squares goes to the integer square root 0x0040113f in edx:eax. ebp leaves holding the low dword of the
// first two squares' sum (the helper may change it), ebx is restored; the flags are those the helper leaves.
// FUNCTION: GP4 0x0050abfe
void __cdecl FUN_0050abfe(gp4::Regs* r) {
    const int64_t x = static_cast<int32_t>(GP4_GLOBAL(uint32_t, 0x009630b4));
    const int64_t y = static_cast<int32_t>(GP4_GLOBAL(uint32_t, 0x009630b8));
    const int64_t z = static_cast<int32_t>(GP4_GLOBAL(uint32_t, 0x009630bc));

    const uint64_t xx = static_cast<uint64_t>(x * x);
    const uint64_t yy = static_cast<uint64_t>(y * y);
    const uint64_t zz = static_cast<uint64_t>(z * z);

    const uint64_t partial = xx + yy;
    const uint32_t partialLow = static_cast<uint32_t>(partial);
    const uint32_t partialHigh = static_cast<uint32_t>(partial >> 32);

    const uint32_t zzLow = static_cast<uint32_t>(zz);
    const uint32_t zzHigh = static_cast<uint32_t>(zz >> 32);
    const uint32_t sumLow = zzLow + partialLow;
    const uint32_t carry = sumLow < zzLow ? 1u : 0u;
    const uint32_t sumHigh = zzHigh + partialHigh + carry;

    gp4::Regs call = *r;
    call.eax = sumLow;
    call.edx = sumHigh;
    call.ebp = partialLow;
    call.ebx = partialHigh;
    call.eflags = gp4::flags::merge(r->eflags, adcFlags32(zzHigh, partialHigh, carry));
    gp4::call_regs(0x0040113f, call);

    r->eax = call.eax;
    r->ecx = call.ecx;
    r->edx = call.edx;
    r->esi = call.esi;
    r->edi = call.edi;
    r->ebp = call.ebp;
    r->eflags = call.eflags;
}
GP4_IMPL(0x0050abfe, FUN_0050abfe, "regs() -> (eax, edx, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32")
