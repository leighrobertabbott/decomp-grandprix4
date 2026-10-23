#include <gp4/gp4.h>
#include <gp4/x87.h>

struct Object_005bc180;
typedef void(__fastcall* Slot18)(Object_005bc180* self, void* /*edx*/, int32_t a, int32_t b, int32_t c);

#pragma pack(push, 1)
struct Object_005bc180 { const uint32_t* Vptr00; };
struct Unknown_005bc180 {
    float Factor00;
    uint8_t Unknown04[4];
    float Scaled08;
    uint8_t Unknown0c[4];
    float Factor10;
    uint8_t Unknown14[4];
    float Scaled18;
    uint8_t Unknown1c[8];
    int32_t Result24;
    uint8_t Unknown28[0xc];
    int32_t Slot34;
    uint8_t Unknown38[0xc8];
};
#pragma pack(pop)

// Stores (float)count * (float constant at 0x005fa12c) at +0x18 when `second` is set, else at +0x08 (and, when
// `notify` is also set and the slot index at +0x34 is nonzero, calls virtual method +0x18 of that table entry
// with (count, 1, 0)). Then stores 0x005bbea0 of the product of the four floats +0x18, +0x10, +0x08, +0x00 at +0x24.
// FUNCTION: GP4 0x005bc180
void __fastcall FUN_005bc180(Unknown_005bc180* self, void* /*edx*/, int32_t count, uint8_t second, uint8_t notify) {
    using namespace gp4::x87;
    const float scaled = narrow_f32(ext_i32(count) * ext_f32(GP4_GLOBAL(float, 0x005fa12c)));
    if (second != 0) {
        self->Scaled18 = scaled;
    } else {
        self->Scaled08 = scaled;
        if (notify != 0 && self->Slot34 != 0) {
            Object_005bc180* object = reinterpret_cast<Object_005bc180*>(
                gp4::thiscall_<0x005bcd00, int32_t>(GP4_GLOBAL(void*, 0x00b471c4), self->Slot34));
            reinterpret_cast<Slot18>(object->Vptr00[0x18 / 4])(object, nullptr, count, 1, 0);
        }
    }
    const float product = narrow_f32(ext_f32(self->Scaled18) * ext_f32(self->Factor10) * ext_f32(self->Scaled08) * ext_f32(self->Factor00));
    self->Result24 = gp4::stdcall_<0x005bbea0, int32_t>(product);
}
GP4_IMPL(0x005bc180, FUN_005bc180, "thiscall(ptr[0x100]:{0:f32, 8:f32, 0x10:f32, 0x18:f32, 0x34:i32{=0,1,2,3}}, i32, i32{=0,1,2,0x100,0x301}, i32{=0,1,2,0x100,0x301}) -> void; gfields={0x00b471c4:ptr[0x100]:{0x14*3/4:ptr[0x40]:{0:u32{=0x005fa5b8}, 4:i32{=4,4,3}, 0x20:i32[-1..4], 0x28:nptr[0x20]:u32{=0,1,2,3,4,5,6,7}}}, 0x00b36b0c*8/4:nptr[0x10]:{0:u32{=0,0x12345678}}, 0x00b3ab10:i32[0..40]}")
