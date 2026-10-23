#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005d50e0 {
    uint8_t Unknown00[0x84]; float Value84; float Value88;
    uint8_t Unknown8c[0xe4]; int32_t Flag170; float Value174;
    uint8_t Unknown178[0x20]; float Value198; float Value19c;
    uint8_t Unknown1a0[8]; float Value1a8; float Value1ac;
};
#pragma pack(pop)

// Computes two derived positions: (+0x198, +0x19c) = (+0x1a8 + +0x84, +0x1ac + +0x88), with the offset
// at +0x174 added to the second component when +0x170 is zero, otherwise to the first.
// FUNCTION: GP4 0x005d50e0
void __fastcall FUN_005d50e0(Unknown_005d50e0* self) {
    if (self->Flag170 == 0) {
        self->Value198 = self->Value1a8 + self->Value84;
        self->Value19c = self->Value1ac + self->Value174 + self->Value88;
    } else {
        self->Value19c = self->Value1ac + self->Value88;
        self->Value198 = self->Value1a8 + self->Value174 + self->Value84;
    }
}
GP4_IMPL(0x005d50e0, FUN_005d50e0,
         "thiscall(ptr[0x1c0]:{0x84:f32, 0x88:f32, 0x170:i32{=0,1,2}, 0x174:f32, 0x1a8:f32, 0x1ac:f32}) -> void")
