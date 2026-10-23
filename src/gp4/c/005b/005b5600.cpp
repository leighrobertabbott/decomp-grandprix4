#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005b5600 {
    uint8_t Unknown00[0x2c];
    int32_t Value2c; uint8_t Flag30; uint8_t Unknown31[3]; int32_t Value34; int32_t Value38;
    uint8_t Unknown3c[0xc4];
};
#pragma pack(pop)

// Runs the base initialiser 0x005bc2e0 on the object, then clears +0x2c, +0x30 (byte), +0x34 and
// +0x38. Returns the object pointer.
// FUNCTION: GP4 0x005b5600
Unknown_005b5600* __fastcall FUN_005b5600(Unknown_005b5600* self, void* /*edx*/) {
    gp4::thiscall_<0x005bc2e0, void>(self);
    self->Value38 = 0;
    self->Value34 = 0;
    self->Value2c = 0;
    self->Flag30 = 0;
    return self;
}
GP4_IMPL(0x005b5600, FUN_005b5600, "thiscall(ptr[0x100]:bytes) -> u32")
