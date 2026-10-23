#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_00464e40 {
    const void* Vtable00;
    uint8_t Unknown04[0x1c0];
};
#pragma pack(pop)

// Constructor: stores the vtable 0x005f06ec, runs the member initialiser 0x00464d60 on the object and returns this.
// FUNCTION: GP4 0x00464e40
Unknown_00464e40* __fastcall FUN_00464e40(Unknown_00464e40* self, void* /*edx*/) {
    self->Vtable00 = GP4_ARRAY(const uint32_t, 0x005f06ec);
    gp4::thiscall_<0x00464d60, void>(self);
    return self;
}
GP4_IMPL(0x00464e40, FUN_00464e40, "thiscall(ptr[0x1c8]:bytes) -> i32; globals=fuzz:i32")
