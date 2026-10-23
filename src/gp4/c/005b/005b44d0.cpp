#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005b44d0 {
    uint32_t Value00;
    uint16_t Count04;
    uint16_t Count06;
    uint32_t Value08;
    uint32_t Value0c;
    uint32_t Value10;
    uint32_t Value14;
    uint32_t Value18;
    uint32_t Value1c;
    uint32_t Value20;
    uint32_t Value24;
};
#pragma pack(pop)

// Clears the 0x28-byte record (a dword, two words, then eight dwords) and returns it.
// FUNCTION: GP4 0x005b44d0
Unknown_005b44d0* __fastcall FUN_005b44d0(Unknown_005b44d0* self, void* /*edx*/) {
    self->Count04 = 0;
    self->Count06 = 0;
    self->Value00 = 0;
    self->Value08 = 0;
    self->Value0c = 0;
    self->Value10 = 0;
    self->Value14 = 0;
    self->Value18 = 0;
    self->Value1c = 0;
    self->Value20 = 0;
    self->Value24 = 0;
    return self;
}
GP4_IMPL(0x005b44d0, FUN_005b44d0, "thiscall(ptr[0x40]:bytes) -> u32")
