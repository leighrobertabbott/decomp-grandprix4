#include <gp4/gp4.h>

// Forwards its two stack arguments to 0x005bd320 on the sub-object at +0x26d0 (`ret 8`).
// FUNCTION: GP4 0x005b7aa0
void __fastcall FUN_005b7aa0(void* self, void* /*edx*/, int32_t first, int32_t second) {
    gp4::thiscall_<0x005bd320, void>((uint8_t*)self + 0x26d0, first, second);
}
GP4_IMPL(0x005b7aa0, FUN_005b7aa0, "thiscall(ptr[0x2800]:bytes, i32, i32) -> void")
