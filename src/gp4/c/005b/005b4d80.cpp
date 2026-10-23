#include <gp4/gp4.h>

// When the object pointer at 0x00b2dd0c is set, forwards both arguments to 0x005b79a0.
// FUNCTION: GP4 0x005b4d80
void __cdecl FUN_005b4d80(int32_t first, int32_t second) {
    if (GP4_GLOBAL(void*, 0x00b2dd0c) != nullptr) {
        gp4::stdcall_<0x005b79a0, void>(first, second);
    }
}
GP4_IMPL(0x005b4d80, FUN_005b4d80, "cdecl(i32{=0,1,2,3,4,5,6,7,0x10001,0x20003,-0x7fffe,0x7fff0005}, i32) -> void; gfields={0x00b2dd0c:nptr[0x2800]:bytes, 0x00b3d52c*8/4:nptr[0x100]:{0:ptr[0x100]:{0x78:u32{=0x005ab250}}}}")
