#include <gp4/gp4.h>

// Thunk: runs 0x005da520 (release of the Bink video, its vertex buffer and texture) on the
// sub-object at +0xe0 of this (`add ecx, 0xe0; jmp 0x5da520`).
// FUNCTION: GP4 0x005d42b0
void __fastcall FUN_005d42b0(void* self, void* /*edx*/) {
    gp4::thiscall_<0x005da520, void>((uint8_t*)self + 0xe0);
}
GP4_IMPL(0x005d42b0, FUN_005d42b0, "thiscall(ptr[0x100]:{0xe0:u32{=0}, 0xe4:nptr[16]:com=IDirect3DVertexBuffer8, 0xe8:nptr[16]:com=IDirect3DTexture8}) -> void; gfields={0x00b2e808:ptr[16]:com=IDirect3DDevice8}")
