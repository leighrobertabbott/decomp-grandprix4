#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005b21d0 { uint8_t Unknown00[4]; int32_t Value04; uint8_t Unknown08[0xf8]; };
#pragma pack(pop)

// Stores a non-zero argument at +4 and returns 0; a zero argument is rejected with 4
// (`ret 4`).
// FUNCTION: GP4 0x005b21d0
int32_t __fastcall FUN_005b21d0(Unknown_005b21d0* self, void* /*edx*/, int32_t value) {
    if (value == 0) {
        return 4;
    }
    self->Value04 = value;
    return 0;
}
GP4_IMPL(0x005b21d0, FUN_005b21d0, "thiscall(ptr[0x100]:bytes, i32{0,1,-1,0x1234}) -> i32")
