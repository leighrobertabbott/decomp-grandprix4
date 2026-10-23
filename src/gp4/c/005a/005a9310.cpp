#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005a9310 {
    uint8_t Unknown00[0x154];
    int32_t Value154;
    int32_t Value158;
    int32_t Value15c;
};
#pragma pack(pop)

// Stores its three stack arguments into the consecutive dwords at +0x154, +0x158 and +0x15c and returns 0.
// FUNCTION: GP4 0x005a9310
int32_t __fastcall FUN_005a9310(Unknown_005a9310* self, void* /*edx*/, int32_t a, int32_t b, int32_t c) {
    self->Value154 = a;
    self->Value15c = c;
    self->Value158 = b;
    return 0;
}
GP4_IMPL(0x005a9310, FUN_005a9310, "thiscall(ptr[0x168]:{0x154*3/4:i32}, i32, i32, i32) -> i32")
