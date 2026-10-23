#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_004d4d20 {
    uint8_t Unknown00[0x20];
    uint32_t Value20;
    uint32_t Value24;
    uint32_t Value28;
};
#pragma pack(pop)

// Calls the empty routine 0x005ae990, copies the dwords at +0x20, +0x24 and +0x28 of the object to the three
// dwords pointed to by its stack arguments, returns 0.
// FUNCTION: GP4 0x004d4d20
int __fastcall FUN_004d4d20(Unknown_004d4d20* self, void* /*edx*/, uint32_t* out20, uint32_t* out24, uint32_t* out28) {
    gp4::cdecl_<0x005ae990, void>();
    *out20 = self->Value20;
    *out24 = self->Value24;
    *out28 = self->Value28;
    return 0;
}
GP4_IMPL(0x004d4d20, FUN_004d4d20, "thiscall(ptr[0x38]:bytes, ptr[8]:bytes, ptr[8]:bytes, ptr[8]:bytes) -> i32")
