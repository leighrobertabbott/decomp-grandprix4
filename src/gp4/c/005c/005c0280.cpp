#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005c0280 {
    uint8_t Unknown00[0x44];
    uint32_t Value44;
    uint8_t Unknown48[0xb8];
};
#pragma pack(pop)

// Constructor: resets the base part with 0x005cd290, runs the sub-object constructor 0x005c0250 on the
// member at +0x40, then stores 0x40000000 at +0x44. Returns this. (The SEH frame the compiler builds
// around the calls is not reproduced.)
// FUNCTION: GP4 0x005c0280
Unknown_005c0280* __fastcall FUN_005c0280(Unknown_005c0280* self, void* /*edx*/) {
    gp4::thiscall_<0x005cd290, void*>(self);
    gp4::thiscall_<0x005c0250, void*>((uint8_t*)self + 0x40);
    self->Value44 = 0x40000000;
    return self;
}
GP4_IMPL(0x005c0280, FUN_005c0280, "thiscall(ptr[0x100]:bytes) -> u32")
