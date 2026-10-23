#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005c24e0 {
    uint8_t Unknown00[0x40];
    float Half40;
    float Half44;
    uint8_t Flag48;
    uint8_t Unknown49[3];
    float Half4c;
    float Half50;
    uint8_t Unknown54[0xac];
};
#pragma pack(pop)

// Resets the object through 0x005cd290, clears the byte at +0x48 and sets the floats at +0x40, +0x44, +0x4c and
// +0x50 to 0.5; returns the object.
// FUNCTION: GP4 0x005c24e0
Unknown_005c24e0* __fastcall FUN_005c24e0(Unknown_005c24e0* self, void* /*edx*/) {
    gp4::thiscall_<0x005cd290, void*>(self);
    self->Flag48 = 0;
    self->Half4c = 0.5f;
    self->Half50 = 0.5f;
    self->Half40 = 0.5f;
    self->Half44 = 0.5f;
    return self;
}
GP4_IMPL(0x005c24e0, FUN_005c24e0, "thiscall(ptr[0x100]:bytes) -> i32")
