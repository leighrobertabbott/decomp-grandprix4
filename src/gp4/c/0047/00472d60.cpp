#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_00472d60 { uint8_t Unknown00[0x24]; uint32_t Value24; uint32_t Value28; uint8_t Unknown2c[0x14]; };
#pragma pack(pop)

// Stores `first` at +0x24 and, at +0x28, `second` (float bits) or, when the float equals the constant
// 0.0f at 0x005f0420, `first` again.
// FUNCTION: GP4 0x00472d60
void __fastcall FUN_00472d60(Unknown_00472d60* self, void* /*edx*/, uint32_t first, float second) {
    self->Value24 = first;
    if (second == GP4_GLOBAL(float, 0x005f0420)) {
        self->Value28 = first;
    } else {
        self->Value28 = *reinterpret_cast<const uint32_t*>(&second);
    }
}
GP4_IMPL(0x00472d60, FUN_00472d60, "thiscall(ptr[0x40]:bytes, u32, u32{=0,0x80000000,0x3f800000,0x40000000,0x7fc00000,0xbf800000}) -> void")
