#include <gp4/gp4.h>
#include <gp4/flags.h>

// Q14 sine/cosine word table lookup for a 16-bit angle: the angle is folded to its absolute value
// (as a signed word), divided by 4 and used as an even byte offset into the table at 0x007c5c5c.
static inline uint32_t foldedIndex(uint16_t angle) {
    if (static_cast<int16_t>(angle) < 0) angle = static_cast<uint16_t>(0u - angle);
    return (static_cast<uint32_t>(angle) >> 2) & 0xfffeu;
}
static inline int32_t sineAt(uint32_t byteIndex) {
    return *reinterpret_cast<const int16_t*>(GP4_ARRAY(const uint8_t, 0x007c5c5c) + byteIndex);
}

// Fills the four table-lookup terms of a rotation: with a = [0x008911f6] + 0x8000 and b = -[0x008911f8]
// (16-bit words), [0x0087559c] = table(|a|), [0x00875598] = table(|0x4000 - a|), [0x00875594] =
// table(|b|), [0x00875590] = table(|0x4000 - b|) (each sign-extended from the word), then
// [0x008755a0] = 0 and [0x008755a4] = 0x4000. Exit: eax = the third term, edx = the fourth term, the
// flags are those of the final `and edx, 0xfffe` (the byte offset of the fourth lookup).
// FUNCTION: GP4 0x0051ebc5
void __cdecl FUN_0051ebc5(gp4::Regs* r) {
    const uint16_t a = static_cast<uint16_t>(GP4_GLOBAL(uint16_t, 0x008911f6) + 0x8000u);
    GP4_GLOBAL(int32_t, 0x0087559c) = sineAt(foldedIndex(a));
    GP4_GLOBAL(int32_t, 0x00875598) = sineAt(foldedIndex(static_cast<uint16_t>(0x4000u - a)));

    const uint16_t b = static_cast<uint16_t>(0u - GP4_GLOBAL(uint16_t, 0x008911f8));
    const int32_t third = sineAt(foldedIndex(b));
    GP4_GLOBAL(int32_t, 0x00875594) = third;
    const uint32_t lastIndex = foldedIndex(static_cast<uint16_t>(0x4000u - b));
    const int32_t fourth = sineAt(lastIndex);
    GP4_GLOBAL(int32_t, 0x00875590) = fourth;

    GP4_GLOBAL(uint32_t, 0x008755a0) = 0u;
    GP4_GLOBAL(uint32_t, 0x008755a4) = 0x4000u;

    r->eax = static_cast<uint32_t>(third);
    r->edx = static_cast<uint32_t>(fourth);
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic32(lastIndex));
}
GP4_IMPL(0x0051ebc5, FUN_0051ebc5, "regs() -> (eax, edx, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x008911f6:u16, 0x008911f8:u16}")
