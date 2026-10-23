#include <gp4/gp4.h>
#include <gp4/flags.h>

// Flags of the one-operand `imul r/m32` (oracle model): CF = OF = the 64-bit product does not fit
// the low dword, PF/ZF/SF come from the low dword, AF = 0.
static inline uint32_t imulFlags32(int64_t product) {
    const uint32_t low = static_cast<uint32_t>(product);
    const bool overflow = product != static_cast<int64_t>(static_cast<int32_t>(low));
    return (overflow ? (gp4::flags::CF | gp4::flags::OF) : 0u) | gp4::flags::szp(low, 32);
}

// 16-bit absolute value as the original computes it: `test r16, 0xffff; jns; neg r16`.
static inline uint16_t abs16(uint16_t value) {
    return (static_cast<int16_t>(value) < 0) ? static_cast<uint16_t>(0u - value) : value;
}

// Cosine word table (Q14, 16384 = 1.0) read at the byte offset (angle >> 2) & 0xfffe.
static inline int32_t cosineTable(uint16_t angle) {
    const uint32_t byteOffset = (static_cast<uint32_t>(angle) >> 2) & 0xfffeu;
    return *reinterpret_cast<const int16_t*>(static_cast<uintptr_t>(0x007c5c5cu + byteOffset));
}

// Direction cosines from the two 16-bit angles at 0x8911f6 and 0x8911f8: with
// u = angle1 + 0x8000, c1 = cos(0x4000 - u), c2 = cos(u), c3 = cos(angle2), d = |cos(0x4000 - angle2)|
// (each through the absolute value and the Q14 cosine table), stores c3 * c1 / d at 0x876fb0 and
// c3 * c2 / d at 0x876fb4 (signed 64/32 truncating divisions). pushal/popal restore every register;
// the flags are those of the last `imul` (idiv leaves them).
// FUNCTION: GP4 0x005524d5
void __cdecl FUN_005524d5(gp4::Regs* r) {
    const uint16_t angle1 = GP4_GLOBAL(uint16_t, 0x008911f6);
    const uint16_t angle2 = GP4_GLOBAL(uint16_t, 0x008911f8);

    const uint16_t shifted = static_cast<uint16_t>(angle1 + 0x8000u);
    const uint16_t complement = static_cast<uint16_t>(0x4000u - shifted);
    const int32_t cosComplement = cosineTable(abs16(complement));
    const int32_t cosShifted = cosineTable(abs16(shifted));

    const int32_t cosAngle2 = cosineTable(abs16(angle2));
    const uint16_t complement2 = static_cast<uint16_t>(0x4000u - angle2);
    int32_t divisor = cosineTable(abs16(complement2));
    if (divisor < 0) {
        divisor = -divisor;
    }

    int32_t remainder;
    const int64_t product1 = static_cast<int64_t>(cosAngle2) * cosComplement;
    GP4_GLOBAL(int32_t, 0x00876fb0) = gp4::idiv64(product1, divisor, &remainder);

    const int64_t product2 = static_cast<int64_t>(cosAngle2) * cosShifted;
    GP4_GLOBAL(int32_t, 0x00876fb4) = gp4::idiv64(product2, divisor, &remainder);

    r->eflags = gp4::flags::merge(r->eflags, imulFlags32(product2));
}
GP4_IMPL(0x005524d5, FUN_005524d5, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x008911f6:u16[0..0xffff], 0x008911f8:u16{=0x10,0x123,0x1234,0x3ffc,0x4000,0x4004,0x5555,0x7ff0,0x8010,0x9000,0xbfff,0xc000,0xe000,0xfff0}}")
