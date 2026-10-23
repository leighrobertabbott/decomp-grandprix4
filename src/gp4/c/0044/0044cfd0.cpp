#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_0044cfd0 {
    uint8_t Unknown00[0x55c];
    uint32_t Value55c;
    uint32_t Value560;
    uint32_t Value564;
    uint32_t Value568;
};
#pragma pack(pop)

// Setter: stores its four stack arguments at +0x55c, +0x560, +0x564 and +0x568.
// FUNCTION: GP4 0x0044cfd0
void __fastcall FUN_0044cfd0(Unknown_0044cfd0* self, void* /*edx*/, uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    self->Value55c = a;
    self->Value560 = b;
    self->Value564 = c;
    self->Value568 = d;
}
GP4_IMPL(0x0044cfd0, FUN_0044cfd0, "thiscall(ptr[0x580]:bytes, u32, u32, u32, u32) -> void")
