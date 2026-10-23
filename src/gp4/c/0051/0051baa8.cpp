#include <gp4/gp4.h>
#include <gp4/flags.h>

// (value << 8) / divisor as the original computes it: the 32-bit product sign-extended to edx:eax,
// shifted left by 8 (shld / shl) and divided by [0x00933a70] with one idiv; only the low word of the
// quotient is used.
static inline uint16_t scaledQuotient(int32_t product) {
    int32_t remainder;
    const int64_t wide = static_cast<int64_t>(product) << 8;
    const int32_t q = gp4::idiv64(wide, GP4_GLOBAL(int32_t, 0x00933a70), &remainder);
    return static_cast<uint16_t>(q);
}

// Interpolates a three-word record of the table at 0x007c535c (record [0x00933a62], or the record at
// 0x007c53d4 when it is 0) by the factor [0x00933a0c] / [0x00933a70] * 256 and stores three words:
// [0x00933a1a] = rec[0]; [0x00933a1c] = clamp(rec[1] - (rec[1] * f << 8) / d, 0, 0x4000) and
// [0x00933a1e] = clamp(rec[2] + ((target - rec[2]) * f << 8) / d, 0, 0x3f00) with target = [0x00933a0a].
// pushal/popal keep every register; the flags are those of the last `cmp ax, 0`.
// FUNCTION: GP4 0x0051baa8
void __cdecl FUN_0051baa8(gp4::Regs* r) {
    const int16_t index = GP4_GLOBAL(int16_t, 0x00933a62);
    const int16_t* rec;
    if (index == 0) {
        rec = GP4_ARRAY(const int16_t, 0x007c53d4);
    } else {
        rec = GP4_ARRAY(const int16_t, 0x007c535c) + static_cast<int16_t>(index * 3);
    }
    const int32_t factor = GP4_GLOBAL(int16_t, 0x00933a0c);

    GP4_GLOBAL(int16_t, 0x00933a1a) = rec[0];

    int16_t value = static_cast<int16_t>(rec[1] - scaledQuotient(rec[1] * factor));
    if (value > 0x4000) value = 0x4000;
    if (value < 0) value = 0;
    GP4_GLOBAL(int16_t, 0x00933a1c) = value;

    const int16_t delta = static_cast<int16_t>(GP4_GLOBAL(int16_t, 0x00933a0a) - rec[2]);
    int16_t second = static_cast<int16_t>(scaledQuotient(delta * factor) + rec[2]);
    if (second > 0x3f00) second = 0x3f00;
    const uint32_t arith = gp4::flags::sub16(static_cast<uint16_t>(second), 0u);
    if (second < 0) second = 0;
    GP4_GLOBAL(int16_t, 0x00933a1e) = second;

    r->eflags = gp4::flags::merge(r->eflags, arith);
}
GP4_IMPL(0x0051baa8, FUN_0051baa8, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x00933a62:u16{=0,0,1,2,3,7,19}, 0x00933a0a:u16, 0x00933a0c:u16, 0x00933a70:i32{=0x100,0x200,0x1000,0x4000,0x10000,-0x100,-0x4000}}")
