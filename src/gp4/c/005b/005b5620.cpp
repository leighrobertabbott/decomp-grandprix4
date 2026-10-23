#include <gp4/gp4.h>

// FUNCTION: GP4 0x005b5620
void __fastcall FUN_005b5620(void* self, void*) {
    gp4::thiscall_<0x005b56e0, void>(self);
    gp4::thiscall_<0x005bc2f0, void>(self);
}
GP4_IMPL(0x005b5620, FUN_005b5620, "thiscall(ptr[0x40]:{0x20:nptr[16]:com=IDirect3DVertexBuffer8}) -> void; globals=fuzz:i32; gfields={0x00b2e808:ptr[16]:com=IDirect3DDevice8}")
