#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005a7680 { uint32_t Unknown00; void* Manager04; };
#pragma pack(pop)

// FUNCTION: GP4 0x005a7680
int32_t __fastcall FUN_005a7680(Unknown_005a7680* self, void* /*edx*/, uint32_t index, uint32_t value) {
    if (self->Manager04 == nullptr) {
        return 0x1b59;
    }
    void* sound = gp4::thiscall_<0x005b1b70, void*>(self->Manager04, index);
    if (sound == nullptr) {
        return 7000;
    }
    return gp4::thiscall_<0x005ab040, int32_t>(sound, value);
}
GP4_IMPL(0x005a7680, FUN_005a7680, "thiscall(ptr[0x10]:{4:nptr[0x20]:{8:ptr[0x20]:{0:u32{=0x005f9a10}, 6:u16[0..3], 8:ptr[0x10]:{0*4/4:nptr[0xb0]:{0x1c:ptr[0x2a0]:{0:u32{=0x005f9eb8}, 4:ptr[0x18]:{0xc:ptr[0x10]:u32{=0,1,2}, 0x10:ptr[4]:bytes}, 0x1c:ptr[0x10]:{0*4/4:ptr[0x40]:{0xc:u32{=0}, 0x10:i32{=-1,0,1}}}, 0x20:ptr[0x10]:bytes, 0x2c:ptr[4]:u8{=0,1}, 0x36:u16[0..4], 0x3c:u8{=0,1}, 0x25c:ptr[0x10]:{0*4/4:nptr[16]:com=IDirectSoundBuffer}, 0x260:ptr[0x10]:{0*4/4:nptr[16]:com=IDirectSound3DBuffer}}, 0x3b:u8{=0,1}, 0x54:u16{=0,1,2,3,0xffff}, 0x56:u8{=0,1}, 0x72:u8{=0,1}}}, 0xc:ptr[8]:bytes}}}, u32{=0,1,2,3,4,0x10001,0xffff0003}, u32{=0,1,2,255,0x10001,0xffff0000}) -> i32; gfields={0x00a05c28:u32{=0,1}, 0x00a05c2c:u32{=0,1}, 0x00a05c30:u32{=0,1}}")
