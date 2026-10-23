#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005cafc0 {
    uint8_t Unknown00[0xc];
    uint8_t Member0c[1];
    uint8_t Unknown0d[0xb];
    uint8_t Member18[4];
    uint8_t Member1c[4];
    uint8_t Member20[4];
};
#pragma pack(pop)

// Reads the base part (0x005cadd0), then this+0x18, +0x1c, +0x20 (4 bytes each) from the in-memory
// stream `handle`, and from build 0x403 on also this+0xc (1 byte).
// FUNCTION: GP4 0x005cafc0
void __fastcall FUN_005cafc0(Unknown_005cafc0* self, void* /*edx*/, int32_t handle) {
    gp4::thiscall_<0x005cadd0, void>(self, handle);
    gp4::cdecl_<0x005c2890, uint32_t>(self->Member18, 4, 1, handle);
    gp4::cdecl_<0x005c2890, uint32_t>(self->Member1c, 4, 1, handle);
    gp4::cdecl_<0x005c2890, uint32_t>(self->Member20, 4, 1, handle);
    if (GP4_GLOBAL(int32_t, 0x00b2ec24) > 0x402) {
        gp4::cdecl_<0x005c2890, uint32_t>(self->Member0c, 1, 1, handle);
    }
}
GP4_IMPL(0x005cafc0, FUN_005cafc0, "thiscall(ptr[0x30]:bytes, i32[0..7]) -> void; gfields={0x00b2ec24:i32{=0,0x402,0x403,0x420,0x421,0x500}, 0x00b47670*32/4:ptr[0x100]:bytes, 0x00b476b0*32/4:i32{=4,5,8,16,40}, 0x00b476d0*32/4:i32{=0,1,2,3}, 0x00b4771b*8/1:u8{=0,0,1}}")
