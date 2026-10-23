#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_0046dfd0 {
    uint8_t Unknown00[0x20];
    int32_t Value20;
    uint8_t Unknown24[4];
    int32_t Value28;
    uint8_t Unknown2c[4];
    uint32_t Block30[0x80];
};
#pragma pack(pop)

// Reset: stores -1 at +0x20, clears the global dword 0x00a49ad4, the dword at +0x28 and the 0x80-dword block
// at +0x30. Returns the object.
// FUNCTION: GP4 0x0046dfd0
Unknown_0046dfd0* __fastcall FUN_0046dfd0(Unknown_0046dfd0* self, void* /*edx*/) {
    self->Value20 = -1;
    GP4_GLOBAL(uint32_t, 0x00a49ad4) = 0;
    for (int i = 0; i < 0x80; i++) {
        self->Block30[i] = 0;
    }
    self->Value28 = 0;
    return self;
}
GP4_IMPL(0x0046dfd0, FUN_0046dfd0, "thiscall(ptr[0x240]:bytes) -> u32; globals=fuzz:i32")
