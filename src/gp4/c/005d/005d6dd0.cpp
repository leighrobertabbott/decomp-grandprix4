#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005d6dd0 {
    uint8_t Unknown00[0x1ed8];
    uint32_t Current1ed8[4];
    uint32_t Saved1ee8[4];
    uint32_t Current1ef8;
    uint32_t Saved1efc;
    uint32_t Current1f00;
    uint32_t Saved1f04;
    uint32_t Current1f08;
    uint32_t Saved1f0c;
    uint32_t Current1f10;
    uint32_t Saved1f14;
    uint8_t Unknown1f18[0x2c];
    uint32_t Value1f44;
    uint8_t Unknown1f48[8];
};
#pragma pack(pop)

// Copies each "current" dword at +0x1ed8..+0x1f10 into its saved slot (+0x1ee8..+0x1f14), sets the
// dword at +0x1f44 to 999999, then continues into 0x005cecc0 (a `jmp`, so it is called here and
// the stack is unwound by this function's own return).
// FUNCTION: GP4 0x005d6dd0
void __fastcall FUN_005d6dd0(Unknown_005d6dd0* self, void* /*edx*/) {
    self->Saved1ee8[0] = self->Current1ed8[0];
    self->Saved1ee8[1] = self->Current1ed8[1];
    self->Saved1ee8[2] = self->Current1ed8[2];
    self->Saved1ee8[3] = self->Current1ed8[3];
    self->Saved1efc = self->Current1ef8;
    self->Saved1f0c = self->Current1f08;
    self->Value1f44 = 999999;
    self->Saved1f04 = self->Current1f00;
    self->Saved1f14 = self->Current1f10;
    gp4::thiscall_<0x005cecc0, void>(self);
}
GP4_IMPL(0x005d6dd0, FUN_005d6dd0, "thiscall(ptr[0x1f50]:bytes) -> void")
