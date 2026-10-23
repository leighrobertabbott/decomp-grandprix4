#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ceed0 {
    int32_t Value00; int32_t Value04; int32_t Value08; int32_t Value0c;
    uint8_t Unknown10[0x28];
    int32_t Value38; uint8_t Flag3c; uint8_t Unknown3d[3]; int32_t Value40;
    uint8_t Unknown44[0xbc];
};
#pragma pack(pop)

// Clears the dwords at +0, +4, +8, +0xc, +0x38 and +0x40 and the byte at +0x3c. Returns the object
// pointer (eax = ecx on entry).
// FUNCTION: GP4 0x005ceed0
Unknown_005ceed0* __fastcall FUN_005ceed0(Unknown_005ceed0* self, void* /*edx*/) {
    self->Value00 = 0;
    self->Value04 = 0;
    self->Flag3c = 0;
    self->Value38 = 0;
    self->Value08 = 0;
    self->Value0c = 0;
    self->Value40 = 0;
    return self;
}
GP4_IMPL(0x005ceed0, FUN_005ceed0, "thiscall(ptr[0x100]:bytes) -> u32")
