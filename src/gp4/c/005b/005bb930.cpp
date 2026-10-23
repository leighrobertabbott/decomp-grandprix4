#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005bb930 {
    uint8_t Unknown00[0x63c];
    uint32_t Member63c;
    uint32_t Member640;
    uint32_t Member644;
    uint32_t Member648;
    uint32_t Member64c;
    uint32_t Member650;
};
#pragma pack(pop)

// Reads six consecutive 4-byte members (+0x63c .. +0x650) from the in-memory stream `handle`.
// FUNCTION: GP4 0x005bb930
void __fastcall FUN_005bb930(Unknown_005bb930* self, void* /*edx*/, int32_t handle) {
    gp4::cdecl_<0x005c2890, uint32_t>(&self->Member63c, 4, 1, handle);
    gp4::cdecl_<0x005c2890, uint32_t>(&self->Member640, 4, 1, handle);
    gp4::cdecl_<0x005c2890, uint32_t>(&self->Member644, 4, 1, handle);
    gp4::cdecl_<0x005c2890, uint32_t>(&self->Member648, 4, 1, handle);
    gp4::cdecl_<0x005c2890, uint32_t>(&self->Member64c, 4, 1, handle);
    gp4::cdecl_<0x005c2890, uint32_t>(&self->Member650, 4, 1, handle);
}
GP4_IMPL(0x005bb930, FUN_005bb930, "thiscall(ptr[0x660]:bytes, i32[0..7]) -> void; gfields={0x00b47670*32/4:ptr[0x100]:bytes, 0x00b476b0*32/4:i32{=4,5,8,16,40}, 0x00b476d0*32/4:i32{=0,1,2,3}, 0x00b4771b*8/1:u8{=0,0,1}}")
