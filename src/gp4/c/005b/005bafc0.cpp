#include <gp4/gp4.h>

// Runs 0x005ccc30 (sets the flag and copies the two globals into the object) and then 0x005ccc50
// (copies them back and rebuilds the vertex buffer) on the same object; the stack argument (`ret 4`) is not used.
// FUNCTION: GP4 0x005bafc0
void __fastcall FUN_005bafc0(void* self, void* /*edx*/, int32_t /*unused*/) {
    gp4::thiscall_<0x005ccc30, void>(self);
    gp4::thiscall_<0x005ccc50, void>(self);
}
GP4_IMPL(0x005bafc0, FUN_005bafc0, "thiscall(ptr[0x100]:{0:nptr[16]:com=IDirect3DVertexBuffer8, 0x14:i32, 0x18:i32}, i32) -> void; gfields={0x00b2e808:ptr[16]:com=IDirect3DDevice8, 0x009ed5bc:i32, 0x009ed5b8:i32}; comfail=off:IDirect3DVertexBuffer8::Lock")
