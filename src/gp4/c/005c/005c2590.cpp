#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005c2590 {
    uint8_t Unknown00[0x48];
    uint8_t Flag48;
};
#pragma pack(pop)

// When the byte flag at +0x48 is clear, tail-calls 0x005cd4d0 on the same object; otherwise returns.
// FUNCTION: GP4 0x005c2590
void __fastcall FUN_005c2590(Unknown_005c2590* self, void* /*edx*/) {
    if (self->Flag48 == 0) {
        gp4::thiscall_<0x005cd4d0, void>(self);
    }
}
GP4_IMPL(0x005c2590, FUN_005c2590, "thiscall(ptr[0x100]:{0:nptr[16]:com=IDirect3DVertexBuffer8, 4:nptr[16]:com=IDirect3DTexture8, 0x14:u32{=0,1}, 0x20:f32, 0x24:f32, 0x28:u32{=0,1}, 0x2c:u8{=0,1}, 0x30:u32{=0}, 0x34:f32, 0x38:f32, 0x48:u8{=0,1}}) -> void; globals=layout=d3ddev_00b2e808; comfail=off")
