#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005bcc20 {
    uint32_t Value00;
    uint32_t Value04;
    uint32_t Value08;
    uint32_t Value0c;
    uint32_t Table10[0x400];
};
#pragma pack(pop)

// Constructor: zeroes the four header dwords and the 0x400-dword table at +0x10 (4 KiB). Returns the
// object.
// FUNCTION: GP4 0x005bcc20
Unknown_005bcc20* __fastcall FUN_005bcc20(Unknown_005bcc20* self, void* /*edx*/)
{
    self->Value08 = 0;
    self->Value0c = 0;
    self->Value00 = 0;
    self->Value04 = 0;
    for (int i = 0; i < 0x400; ++i) {
        self->Table10[i] = 0;
    }
    return self;
}
GP4_IMPL(0x005bcc20, FUN_005bcc20, "thiscall(ptr[0x1020]:bytes) -> u32")
