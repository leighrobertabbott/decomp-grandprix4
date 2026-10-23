#include <gp4/gp4.h>
#include <gp4/x87.h>
#pragma pack(push, 1)
struct Unknown_005d86b0 { uint8_t Unknown00[0x108]; float Value108; float Value10c; float Value110; float Value114; uint32_t Unknown118; uint32_t Value11c; };
#pragma pack(pop)
// FUNCTION: GP4 0x005d86b0
void __fastcall FUN_005d86b0(Unknown_005d86b0* self, void*, int32_t axis, float value, uint32_t copy) {
    if (self->Value11c) {
        float result = gp4::x87::narrow_f32(gp4::x87::fchs(gp4::x87::ext_f32(value)));
        if (axis == 0) self->Value114 = result;
        else self->Value110 = result;
        if ((uint8_t)copy) {
            GP4_FIELD(uint32_t, self, 0x108) = GP4_FIELD(uint32_t, self, 0x110);
            GP4_FIELD(uint32_t, self, 0x10c) = GP4_FIELD(uint32_t, self, 0x114);
        }
    }
}
GP4_IMPL(0x005d86b0, FUN_005d86b0, "thiscall(ptr[0x124]:{*bytes, 0x108:f32, 0x10c:f32, 0x110:f32, 0x114:f32, 0x11c:u32{=0,1}}, i32{=0,1,-1}, f32, u32{=0,1,256,257}) -> void")
