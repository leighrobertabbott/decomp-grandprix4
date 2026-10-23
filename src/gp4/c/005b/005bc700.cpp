#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005bc700 { uint8_t Unknown00[4]; float Result04; float Result08; float Base0c; float Base10; uint8_t Unknown14[0xec]; };
#pragma pack(pop)

// Stores the two float stack arguments plus the base values at +0xc / +0x10 into +4 / +8
// (`ret 8`).
// FUNCTION: GP4 0x005bc700
void __fastcall FUN_005bc700(Unknown_005bc700* self, void* /*edx*/, float x, float y) {
    self->Result04 = x + self->Base0c;
    self->Result08 = y + self->Base10;
}
GP4_IMPL(0x005bc700, FUN_005bc700, "thiscall(ptr[0x100]:{0xc:f32, 0x10:f32}, f32, f32) -> void")
