#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005c5430 {
    uint8_t Unknown00[0xf8];
    uint32_t Value0f8;
    uint8_t Unknown0fc[0x29c];
    uint32_t Value398;
    uint32_t Value39c;
    uint32_t Value3a0;
    uint32_t Value3a4;
    uint32_t Value3a8;
    uint8_t Unknown3ac[0x54];
};
#pragma pack(pop)

// Copies the dwords at +0x398 to +0x39c, +0x3a0 to +0x3a4 and +0x3a8 to +0xf8 of the object, then continues in
// 0x005cecc0 (`jmp`) on the same object.
// FUNCTION: GP4 0x005c5430
void __fastcall FUN_005c5430(Unknown_005c5430* self, void* /*edx*/) {
    self->Value39c = self->Value398;
    self->Value3a4 = self->Value3a0;
    self->Value0f8 = self->Value3a8;
    gp4::thiscall_<0x005cecc0, void>(self);
}
GP4_IMPL(0x005c5430, FUN_005c5430, "thiscall(ptr[0x400]:bytes) -> void")
