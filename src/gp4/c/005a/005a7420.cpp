#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005a7420 { uint32_t Unknown00; void* Manager04; };
#pragma pack(pop)

// FUNCTION: GP4 0x005a7420
int32_t __fastcall FUN_005a7420(Unknown_005a7420* self, void* /*edx*/, uint32_t index, float x, float y, float z) {
    if (self->Manager04 == nullptr) {
        return 0x1b59;
    }
    void* sound = gp4::thiscall_<0x005b1b70, void*>(self->Manager04, index);
    if (sound == nullptr) {
        return 7000;
    }
    return gp4::thiscall_<0x005aa660, int32_t>(sound, x, y, z);
}
GP4_IMPL(0x005a7420, FUN_005a7420, "thiscall(ptr[0x10]:{4:nptr[0x20]:{8:ptr[0x20]:{0:u32{=0x005f9a10}, 6:u16[0..3], 8:ptr[0x10]:{0*4/4:nptr[0xb0]:{0x1c:ptr[0x2a0]:{0:u32{=0x005f9eb8}, 0x130*24/4:f32, 0x25c:ptr[0x80]:{0*32/4:nptr[16]:com=IDirectSoundBuffer}, 0x260:ptr[0x80]:{0*32/4:nptr[16]:com=IDirectSound3DBuffer}}, 0x54:u16[0..31], 0x56:u8{=0,1}, 0x70:u16{=0,1,2,3,0xffff}, 0x8c:i8{=-3,-2,-1,0}}}, 0xc:ptr[8]:bytes}}}, u32{=0,1,2,3,4,0x10001,0xffff0003}, f32, f32, f32) -> i32")
