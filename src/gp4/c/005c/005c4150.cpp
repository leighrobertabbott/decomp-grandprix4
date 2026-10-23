#include <gp4/gp4.h>

// FUNCTION: GP4 0x005c4150
void __fastcall FUN_005c4150(uint8_t* self, void*) {
    gp4::thiscall_<0x005c41a0, void>(self);
    gp4::thiscall_<0x005bc2f0, void>(self + 0x10);
}
GP4_IMPL(0x005c4150, FUN_005c4150, "thiscall(ptr[0x60]:{8:nptr[0x10]:{8:nptr[0x10]:{8:nptr[0x10]:{8:u32{=0}}}}, 0x30:nptr[16]:com=IDirect3DVertexBuffer8}) -> void; globals=fuzz:i32; gfields={0x00b2e808:ptr[16]:com=IDirect3DDevice8}")
