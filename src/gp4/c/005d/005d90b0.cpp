#include <gp4/gp4.h>

// Runs the state-advance routine 0x005ce880 on the object, then the vertex-buffer release routine
// 0x005cd720 on the sub-object at +0xe0.
// FUNCTION: GP4 0x005d90b0
void __fastcall FUN_005d90b0(void* self, void* /*edx*/) {
    gp4::thiscall_<0x005ce880, void>(self);
    gp4::thiscall_<0x005cd720, void>((uint8_t*)self + 0xe0);
}
GP4_IMPL(0x005d90b0, FUN_005d90b0, "thiscall(ptr[0x110]:{0x4c:i32{=0,1,2,3,4,5,6,7,8,9,10,11,12}, 0xe0:nptr[16]:com=IDirect3DVertexBuffer8, 0xf4:i32{=0,1}, 0xfc:nptr[0x40]:bytes}) -> void; gfields={0x00b2e808:ptr[16]:com=IDirect3DDevice8, 0x00b2e5b4:u32{=0}}")
