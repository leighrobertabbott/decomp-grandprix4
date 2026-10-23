#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005cad60 {
    const uint32_t* Vptr00;
    uint32_t Value04;
    uint32_t Value08;
    uint8_t Flag0c;
    uint8_t Flag0d;
    uint8_t Unknown0e[2];
    uint32_t Value10;
    uint32_t Value14;
};
#pragma pack(pop)

// Constructor: vtable pointer 0x005fa374 at +0, then zeroes the dwords +4, +8, +0x10, +0x14 and the bytes
// +0xc, +0xd. Returns the object.
// FUNCTION: GP4 0x005cad60
Unknown_005cad60* __fastcall FUN_005cad60(Unknown_005cad60* self, void* /*edx*/) {
    self->Vptr00 = GP4_ARRAY(const uint32_t, 0x005fa374);
    self->Value04 = 0;
    self->Value08 = 0;
    self->Flag0c = 0;
    self->Flag0d = 0;
    self->Value10 = 0;
    self->Value14 = 0;
    return self;
}
GP4_IMPL(0x005cad60, FUN_005cad60, "thiscall(ptr[0x100]:bytes) -> u32")
