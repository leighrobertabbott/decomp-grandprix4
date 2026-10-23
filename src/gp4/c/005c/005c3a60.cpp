#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005c3a60 {
    uint8_t Unknown00[4];
    uint32_t Value04;
    uint8_t Flag08;
    uint8_t Unknown09[3];
    uint32_t Value0c;
    uint32_t Value10;
    uint8_t Flag14;
    uint8_t Unknown15[3];
    uint32_t Value18;
    uint32_t Value1c;
};
#pragma pack(pop)

// Resets the object: dwords +4, +0xc, +0x10, +0x18, +0x1c and byte +0x14 to 0, byte +8 to 1. Returns the
// object (eax = ecx on entry).
// FUNCTION: GP4 0x005c3a60
Unknown_005c3a60* __fastcall FUN_005c3a60(Unknown_005c3a60* self, void* /*edx*/) {
    self->Value0c = 0;
    self->Value10 = 0;
    self->Flag08 = 1;
    self->Value04 = 0;
    self->Flag14 = 0;
    self->Value18 = 0;
    self->Value1c = 0;
    return self;
}
GP4_IMPL(0x005c3a60, FUN_005c3a60, "thiscall(ptr[0x100]:bytes) -> u32")
