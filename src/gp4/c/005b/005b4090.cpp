#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005b4090 {
    const uint32_t* Vptr00;
    uint8_t Unknown04[0x3c];
    uint32_t Value40;
    uint32_t Value44;
    uint8_t Unknown48[4];
    uint32_t Value4c;
    uint8_t Unknown50[0x100];
};
#pragma pack(pop)

typedef void(__thiscall* Unknown_005b4090_Slot)(Unknown_005b4090* self, uint32_t first, uint32_t second);

// Stores the argument at +0x44, then calls virtual method 0xe4 / 4 of the object with the dwords at +0x4c
// and +0x40 (the pushed order is +0x40 first). Returns 0.
// FUNCTION: GP4 0x005b4090
uint32_t __fastcall FUN_005b4090(Unknown_005b4090* self, void* /*edx*/, uint32_t value) {
    const uint32_t* vtable = self->Vptr00;
    self->Value44 = value;
    reinterpret_cast<Unknown_005b4090_Slot>(vtable[0xe4 / 4])(self, self->Value4c, self->Value40);
    return 0;
}
GP4_IMPL(0x005b4090, FUN_005b4090, "thiscall(ptr[0x150]:{0:ptr[0x200]:{0xe4:u32{=0x005ac6b0}}, 0x40:u32, 0x4c:u32}, i32) -> u32")
