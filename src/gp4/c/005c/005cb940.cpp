#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005cb940 {
    const uint32_t* Vptr00;
    uint8_t Unknown04[0x14];
    uint32_t Value18;
    uint32_t Value1c;
    uint32_t Value20;
    uint32_t Value24;
    uint32_t Value28;
    uint32_t Flag2c;
    uint8_t Flag30;
    uint8_t Unknown31[7];
};
#pragma pack(pop)

// Constructor: runs the base constructor FUN_005cad60, sets the vtable pointer 0x005fa5b8, zeroes the dwords
// +0x18..+0x28 and the byte +0x30, sets the dword +0x2c to 1. Returns the object.
// FUNCTION: GP4 0x005cb940
Unknown_005cb940* __fastcall FUN_005cb940(Unknown_005cb940* self, void* /*edx*/) {
    gp4::thiscall_<0x005cad60, uint32_t>(self);
    self->Vptr00 = GP4_ARRAY(const uint32_t, 0x005fa5b8);
    self->Value18 = 0;
    self->Value1c = 0;
    self->Value20 = 0;
    self->Value24 = 0;
    self->Value28 = 0;
    self->Flag30 = 0;
    self->Flag2c = 1;
    return self;
}
GP4_IMPL(0x005cb940, FUN_005cb940, "thiscall(ptr[0x40]:bytes) -> u32")
