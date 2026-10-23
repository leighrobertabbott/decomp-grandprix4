#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005a7540 { uint32_t Unknown00; void* Manager04; };
#pragma pack(pop)

// Looks the entry `index` up in the manager at +4 (0x005b1b70) and forwards `value` to its method
// 0x005aada0. Returns 0x1b59 when there is no manager and 7000 when the entry does not exist.
// FUNCTION: GP4 0x005a7540
int32_t __fastcall FUN_005a7540(Unknown_005a7540* self, void* /*edx*/, uint32_t index, uint32_t value) {
    if (self->Manager04 == nullptr) {
        return 0x1b59;
    }
    void* sound = gp4::thiscall_<0x005b1b70, void*>(self->Manager04, index);
    if (sound == nullptr) {
        return 7000;
    }
    return gp4::thiscall_<0x005aada0, int32_t>(sound, value);
}
GP4_IMPL(0x005a7540, FUN_005a7540,
         "thiscall(ptr[0x10]:{4:nptr[0x20]:{8:ptr[0x20]:{0:u32{=0x005f9a10}, 6:u16[0..3], 8:ptr[0x10]:{0*4/4:nptr[0x100]:{0x1c:ptr[0x100]:{0:ptr[0xa0]:{0x8c:u32{=0x005bc6e0,0x005a82a0}, 0x90:u32{=0x005bc6e0,0x005a82a0}}}, 0x54:u16, 0x56:u8{=0,1,1}, 0x72:u8{=0,1}, 0x76:u8{=0,1}, 0x9c:f32[-4..4]}}, 0xc:ptr[8]:bytes}}}, u32{=0,1,2,3,4,0x10001,0xffff0003}, u32{0,1,2,3,100,0x10001,0xffff0003,0xffffffff}) -> i32")
