#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005cd290 {
    uint32_t Value00;
    uint32_t Value04;
    uint32_t Value08;
    uint32_t Value0c;
    uint32_t Value10;
    uint32_t Value14;
    uint8_t Unknown18[4];
    uint32_t Value1c;
    float One20;
    float One24;
    uint32_t Value28;
    uint8_t Unknown2c[4];
    uint32_t Value30;
    uint8_t Unknown34[8];
    uint32_t Value3c;
};
#pragma pack(pop)

// Resets the object: zeroes the dwords +0, +4, +8, +0xc, +0x10, +0x14, +0x1c, +0x28, +0x30, +0x3c and sets
// the floats +0x20 and +0x24 to 1.0. Returns the object.
// FUNCTION: GP4 0x005cd290
Unknown_005cd290* __fastcall FUN_005cd290(Unknown_005cd290* self, void* /*edx*/) {
    self->Value00 = 0;
    self->Value04 = 0;
    self->Value08 = 0;
    self->Value0c = 0;
    self->Value14 = 0;
    self->Value10 = 0;
    self->Value28 = 0;
    self->Value3c = 0;
    self->Value1c = 0;
    self->One20 = 1.0f;
    self->One24 = 1.0f;
    self->Value30 = 0;
    return self;
}
GP4_IMPL(0x005cd290, FUN_005cd290, "thiscall(ptr[0x40]:bytes) -> u32")
