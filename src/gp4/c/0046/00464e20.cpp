#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_00464e20 {
    uint8_t Unknown00[4];
    void* Source04;
    int32_t Value08;
};
#pragma pack(pop)

// Stores the two arguments at +4 and +8, then runs the member routine 0x00464fb0 on the object (which
// reads the source object at +4). `ret 8`.
// FUNCTION: GP4 0x00464e20
void __fastcall FUN_00464e20(Unknown_00464e20* self, void* /*edx*/, void* source, int32_t value) {
    self->Source04 = source;
    self->Value08 = value;
    gp4::thiscall_<0x00464fb0, void>(self);
}
GP4_IMPL(0x00464e20, FUN_00464e20, "thiscall(ptr[0x1c8]:bytes, ptr[0x260]:{0x23c:u8{=0,1}, 0x244:f32, 0x248:f32, 0x24c:f32}, i32) -> void")
