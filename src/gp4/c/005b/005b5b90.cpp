#include <gp4/gp4.h>

// Thunk: runs 0x005b5700 on the sub-object at +0x18 of this (`add ecx, 0x18; jmp 0x5b5700`).
// FUNCTION: GP4 0x005b5b90
void __fastcall FUN_005b5b90(void* self, void* /*edx*/) {
    gp4::thiscall_<0x005b5700, void>((uint8_t*)self + 0x18);
}
GP4_IMPL(0x005b5b90, FUN_005b5b90, "thiscall(ptr[0x100]:{0x48:u8{=0}}) -> void; gfields={0x00b471c4:ptr[0x400]:{0x300:ptr[0x80]:{0:u32{=0x005fa5b8}, 4:i32{=4}}}}")
