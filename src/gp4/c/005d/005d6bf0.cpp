#include <gp4/gp4.h>

// Forwards its four stack arguments, in order, to the state-switch routine 0x005ce930 on the same
// object (ecx is passed through untouched; `ret 0x10`).
// FUNCTION: GP4 0x005d6bf0
void __fastcall FUN_005d6bf0(void* self, void* /*edx*/, int32_t first, int32_t second, int32_t third, int32_t fourth) {
    gp4::thiscall_<0x005ce930, void>(self, first, second, third, fourth);
}
GP4_IMPL(0x005d6bf0, FUN_005d6bf0, "thiscall(ptr[0x100]:{0x3c:i32{=0,1}, 0x40:i32{=0,1}, 0x44:i32{=0,1}, 0x4c:i32[0..10], 0xdc:i32{=0}}, i32[0..10], i32, i32{=0,1}, i32{=0,5}) -> void")
