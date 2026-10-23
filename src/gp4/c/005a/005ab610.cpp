#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ab610 {
    uint8_t Unknown00[0x10];
    int32_t Value10;
    uint8_t Byte14;
};
#pragma pack(pop)

// When the dword at +0x10 is set returns 4000 (0xfa0); otherwise stores the byte at +0x14 through the
// pointer argument and returns 0.
// FUNCTION: GP4 0x005ab610
int32_t __fastcall FUN_005ab610(Unknown_005ab610* self, void* /*edx*/, uint8_t* out)
{
    if (self->Value10 != 0) {
        return 4000;
    }
    *out = self->Byte14;
    return 0;
}
GP4_IMPL(0x005ab610, FUN_005ab610, "thiscall(ptr[0x20]:{*bytes, 0x10:i32{=0,0,1,5}}, ptr[8]:bytes) -> i32")
