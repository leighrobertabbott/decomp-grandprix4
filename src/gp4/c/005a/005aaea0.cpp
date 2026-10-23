#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005aaea0 { uint8_t Unknown00[0x5c]; uint8_t Value5c; uint8_t Unknown5d[0xa3]; };
#pragma pack(pop)

// Accepts the low byte of the argument when it is 8 or 0x10: stores it at +0x5c of the object and returns 0;
// any other value returns 0x1772.
// FUNCTION: GP4 0x005aaea0
int32_t __fastcall FUN_005aaea0(Unknown_005aaea0* self, void* /*edx*/, int32_t value) {
    const uint8_t bits = (uint8_t)value;
    if (bits == 0x10 || bits == 8) {
        self->Value5c = bits;
        return 0;
    }
    return 0x1772;
}
GP4_IMPL(0x005aaea0, FUN_005aaea0, "thiscall(ptr[0x100]:bytes, i32{0x10,8,0x110,0x108,1,0xff}) -> i32")
