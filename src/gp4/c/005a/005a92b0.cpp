#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005a92b0 {
    uint8_t Unknown00[0x130];
    int32_t Value130;
    int32_t Value134;
    int32_t Value138;
};
#pragma pack(pop)

// Stores its three stack arguments into the consecutive dwords at +0x130, +0x134 and +0x138 and returns 0.
// FUNCTION: GP4 0x005a92b0
int32_t __fastcall FUN_005a92b0(Unknown_005a92b0* self, void* /*edx*/, int32_t a, int32_t b, int32_t c) {
    self->Value130 = a;
    self->Value138 = c;
    self->Value134 = b;
    return 0;
}
GP4_IMPL(0x005a92b0, FUN_005a92b0, "thiscall(ptr[0x140]:{0x130*3/4:i32}, i32, i32, i32) -> i32")
