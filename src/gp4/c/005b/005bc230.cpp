#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005bc230 { uint8_t Unknown00[0x2c]; uint8_t Member2c[4]; uint8_t Member30[4]; uint8_t Member34[4]; uint8_t Member38[4]; };
#pragma pack(pop)

// Reads four consecutive 4-byte members (+0x2c, +0x30, +0x34, +0x38) from the in-memory stream `handle`.
// FUNCTION: GP4 0x005bc230
void __fastcall FUN_005bc230(Unknown_005bc230* self, void* /*edx*/, int32_t handle) {
    gp4::cdecl_<0x005c2890, uint32_t>(self->Member2c, 4, 1, handle);
    gp4::cdecl_<0x005c2890, uint32_t>(self->Member30, 4, 1, handle);
    gp4::cdecl_<0x005c2890, uint32_t>(self->Member34, 4, 1, handle);
    gp4::cdecl_<0x005c2890, uint32_t>(self->Member38, 4, 1, handle);
}
GP4_IMPL(0x005bc230, FUN_005bc230, "thiscall(ptr[0x48]:bytes, i32[0..7]) -> void; gfields={0x00b47670*32/4:ptr[0x100]:bytes, 0x00b476b0*32/4:i32{=4,5,8,16,40}, 0x00b476d0*32/4:i32{=0,1,2,3}, 0x00b4771b*8/1:u8{=0,0,1}}")
