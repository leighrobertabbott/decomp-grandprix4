#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ab780 { uint8_t Unknown00[0x10]; int32_t Value10; uint8_t Unknown14[0xec]; };
#pragma pack(pop)

// Stores a non-zero argument at +0x10 and returns 0; a zero argument is rejected with 4
// (`ret 4`).
// FUNCTION: GP4 0x005ab780
int32_t __fastcall FUN_005ab780(Unknown_005ab780* self, void* /*edx*/, int32_t value) {
    if (value == 0) {
        return 4;
    }
    self->Value10 = value;
    return 0;
}
GP4_IMPL(0x005ab780, FUN_005ab780, "thiscall(ptr[0x100]:bytes, i32{0,1,-1,0x1234}) -> i32")
