#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_004d4cf0 {
    uint8_t Unknown00[0x14];
    uint32_t Value14;
    uint32_t Value18;
    uint32_t Value1c;
};
#pragma pack(pop)

// Calls the empty routine 0x005ae990, copies the dwords at +0x14, +0x18 and +0x1c of the object to the three
// dwords pointed to by its stack arguments, returns 0.
// FUNCTION: GP4 0x004d4cf0
int __fastcall FUN_004d4cf0(Unknown_004d4cf0* self, void* /*edx*/, uint32_t* out14, uint32_t* out18, uint32_t* out1c) {
    gp4::cdecl_<0x005ae990, void>();
    *out14 = self->Value14;
    *out18 = self->Value18;
    *out1c = self->Value1c;
    return 0;
}
GP4_IMPL(0x004d4cf0, FUN_004d4cf0, "thiscall(ptr[0x28]:bytes, ptr[8]:bytes, ptr[8]:bytes, ptr[8]:bytes) -> i32")
