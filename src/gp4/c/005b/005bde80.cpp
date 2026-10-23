#include <gp4/gp4.h>
#include <gp4/x87.h>

#pragma pack(push, 1)
struct Unknown_005bde80 {
    uint8_t Unknown00[0x64];
    uint32_t Value64;
    uint32_t Value68;
    uint8_t Unknown6c[0x18];
    uint32_t Value84;
    uint32_t Value88;
    uint8_t Unknown8c[0x68];
    uint8_t Part0f4[0x60];
    void* Object154;
};
#pragma pack(pop)

union FloatBits_005bde80 {
    float value;
    uint32_t bits;
};

// Stores the position pair (a float and a dword) at +0x84/+0x88, and also at +0x64/+0x68 when `commit`
// is set (low byte), hands the pair to the sub-object at +0xf4 (0x005cf340 stores it at its +0x10/+0x14)
// and, when there is an object at +0x154, gives it the pair with the float reduced by the global float at
// 0x00b4766c (0x005cd400 stores it at its +0x34/+0x38). The dwords are copied as raw bits; the
// subtraction is x87: fld dword, fsub dword, fstp dword.
// FUNCTION: GP4 0x005bde80
void __fastcall FUN_005bde80(Unknown_005bde80* self, void* /*edx*/, uint32_t firstBits, uint32_t second, uint32_t commit) {
    if (static_cast<uint8_t>(commit) != 0) {
        self->Value64 = firstBits;
        self->Value68 = second;
    }
    self->Value84 = firstBits;
    self->Value88 = second;
    gp4::thiscall_<0x005cf340, void>(self->Part0f4, static_cast<int32_t>(firstBits), static_cast<int32_t>(second));
    if (self->Object154 != nullptr) {
        FloatBits_005bde80 first;
        first.bits = firstBits;
        FloatBits_005bde80 reduced;
        reduced.value = gp4::x87::narrow_f32(gp4::x87::ext_f32(first.value) - gp4::x87::ext_f32(GP4_GLOBAL(float, 0x00b4766c)));
        gp4::thiscall_<0x005cd400, int32_t>(self->Object154, static_cast<int32_t>(reduced.bits), static_cast<int32_t>(second));
    }
}
GP4_IMPL(0x005bde80, FUN_005bde80, "thiscall(ptr[0x160]:{*bytes, 0x154:nptr[0x100]:bytes}, f32, u32, u32{=0,1,2,0x100,0xffffff00}) -> void; gfields={0x00b4766c:f32}")
