#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005cadd0 { uint8_t Unknown00[8]; uint8_t Member08[4]; uint8_t Unknown0c; uint8_t Member0d[1]; };
#pragma pack(pop)

// Reads this+8 (4 bytes) from the in-memory stream `handle`, and from build 0x421 on also
// this+0xd (1 byte).
// FUNCTION: GP4 0x005cadd0
void __fastcall FUN_005cadd0(Unknown_005cadd0* self, void* /*edx*/, int32_t handle) {
    gp4::cdecl_<0x005c2890, uint32_t>(self->Member08, 4, 1, handle);
    if (GP4_GLOBAL(int32_t, 0x00b2ec24) > 0x420) {
        gp4::cdecl_<0x005c2890, uint32_t>(self->Member0d, 1, 1, handle);
    }
}
GP4_IMPL(0x005cadd0, FUN_005cadd0, "thiscall(ptr[0x20]:bytes, i32[0..7]) -> void; gfields={0x00b2ec24:i32{=0,0x420,0x421,0x500}, 0x00b47670*32/4:ptr[0x100]:bytes, 0x00b476b0*32/4:i32{=4,5,8,16,40}, 0x00b476d0*32/4:i32{=0,1,2,3}, 0x00b4771b*8/1:u8{=0,0,1}}")
