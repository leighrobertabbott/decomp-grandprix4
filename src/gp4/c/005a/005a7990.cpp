#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005a7990 { uint32_t Unknown00; void* Manager04; };
struct Unknown_005a7990_Sound { uint8_t Unknown00[0x8c]; uint8_t Byte8c; };
#pragma pack(pop)

// Looks the entry `index` up in the manager at +4 (0x005b1b70) and stores the low byte of `value` at +0x8c
// of the entry; returns 0. Returns 0x1b59 when there is no manager and 7000 when the entry does not exist.
// FUNCTION: GP4 0x005a7990
int32_t __fastcall FUN_005a7990(Unknown_005a7990* self, void* /*edx*/, uint32_t index, uint32_t value) {
    if (self->Manager04 == nullptr) {
        return 0x1b59;
    }
    Unknown_005a7990_Sound* sound = gp4::thiscall_<0x005b1b70, Unknown_005a7990_Sound*>(self->Manager04, index);
    if (sound == nullptr) {
        return 7000;
    }
    sound->Byte8c = static_cast<uint8_t>(value);
    return 0;
}
GP4_IMPL(0x005a7990, FUN_005a7990, "thiscall(ptr[0x10]:{4:nptr[0x20]:{8:ptr[0x20]:{0:u32{=0x005f9a10}, 6:u16[0..3], 8:ptr[0x10]:{0*4/4:nptr[0xb0]:bytes}, 0xc:ptr[8]:bytes}}}, u32{=0,1,2,3,4,0x10001,0xffff0003}, u32{=0,1,2,255,0x10001,0xffff0000}) -> i32")
