#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005cbe00 { uint8_t Unknown00[0x18]; uint8_t Member18[1]; uint8_t Unknown19[0xe7]; };
#pragma pack(pop)

// Reads this+8 (and this+0xd) from the in-memory stream `handle` through 0x005cadd0, then reads one byte of the
// same stream to this+0x18 (0x005c2890 with size 1, count 1); returns that read's byte count (left in eax).
// FUNCTION: GP4 0x005cbe00
uint32_t __fastcall FUN_005cbe00(Unknown_005cbe00* self, void* /*edx*/, int32_t handle) {
    gp4::thiscall_<0x005cadd0, void>(self, handle);
    return gp4::cdecl_<0x005c2890, uint32_t>(self->Member18, 1, 1, handle);
}
GP4_IMPL(0x005cbe00, FUN_005cbe00, "thiscall(ptr[0x100]:bytes, i32[0..7]) -> u32; gfields={0x00b2ec24:i32{=0,0x420,0x421,0x500}, 0x00b47670*32/4:ptr[0x100]:bytes, 0x00b476b0*32/4:i32{=4,5,8,16,40}, 0x00b476d0*32/4:i32{=0,1,2,3}, 0x00b4771b*8/1:u8{=0,0,1}}")
