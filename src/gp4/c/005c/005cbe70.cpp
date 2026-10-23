#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005cbe70 {
    uint32_t Value00;
    uint32_t Value04;
    uint32_t Value08;
    uint16_t Value0c;
    uint8_t Unknown0e[0xfe];
    uint32_t Value10c;
    uint8_t Unknown110[4];
    uint32_t Value114;
    uint8_t Unknown118[8];
};
#pragma pack(pop)

// Resets the object: dwords +0, +4, +8, +0x10c, +0x114 and the word +0xc to 0. Returns the object.
// FUNCTION: GP4 0x005cbe70
Unknown_005cbe70* __fastcall FUN_005cbe70(Unknown_005cbe70* self, void* /*edx*/) {
    self->Value00 = 0;
    self->Value04 = 0;
    self->Value08 = 0;
    self->Value0c = 0;
    self->Value10c = 0;
    self->Value114 = 0;
    return self;
}
GP4_IMPL(0x005cbe70, FUN_005cbe70, "thiscall(ptr[0x120]:bytes) -> u32")
