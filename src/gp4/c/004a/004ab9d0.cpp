#include <gp4/gp4.h>

// Per-tick update of a smoothing level: bumps the counter at 0x00a70994, steps the value at 0x00a70a0c by
// one toward 2*level+1 (level = the signed byte 0x00a6c120 when above 2, else 0), derives the two screen
// constants 0x0065f034 / 0x0065f030 from the byte and clears 0x00a70a34.
// FUNCTION: GP4 0x004ab9d0
void __cdecl FUN_004ab9d0() {
    GP4_GLOBAL(int32_t, 0x00a70994) = GP4_GLOBAL(int32_t, 0x00a70994) + 1;
    int8_t level = GP4_GLOBAL(int8_t, 0x00a6c120);
    int32_t target = (level > 2 ? (int32_t)level : 0) * 2 + 1;
    int32_t current = GP4_GLOBAL(int32_t, 0x00a70a0c);
    if (current < target) {
        current = current + 1;
        GP4_GLOBAL(int32_t, 0x00a70a0c) = current;
    }
    if (current > target) {
        current = current - 1;
        GP4_GLOBAL(int32_t, 0x00a70a0c) = current;
    }
    GP4_GLOBAL(int32_t, 0x0065f034) = 0xff - (int32_t)level * 8;
    GP4_GLOBAL(int32_t, 0x0065f030) = 0x2c - (int32_t)level * 8;
    GP4_GLOBAL(int32_t, 0x00a70a34) = 0;
}
GP4_IMPL(0x004ab9d0, FUN_004ab9d0, "cdecl() -> void; globals=fuzz:i32; gfields={0x00a6c120:i8[-4..9], 0x00a70a0c:i32[-2..22]}")
