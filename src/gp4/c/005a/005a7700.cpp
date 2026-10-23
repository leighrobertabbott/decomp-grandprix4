#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005a7700_Sound { uint8_t Unknown00[0x60]; uint32_t Value60; };
struct Unknown_005a7700 { uint32_t Unknown00; void* Manager04; };
#pragma pack(pop)

// Looks the entry `index` up in the manager at +4 (0x005b1b70) and stores its dword at +0x60 through
// `out`. Returns 0x1b59 when there is no manager and 7000 when the entry does not exist.
// FUNCTION: GP4 0x005a7700
int32_t __fastcall FUN_005a7700(Unknown_005a7700* self, void* /*edx*/, uint32_t index, uint32_t* out) {
    if (self->Manager04 == nullptr) {
        return 0x1b59;
    }
    Unknown_005a7700_Sound* sound = gp4::thiscall_<0x005b1b70, Unknown_005a7700_Sound*>(self->Manager04, index);
    if (sound == nullptr) {
        return 7000;
    }
    *out = sound->Value60;
    return 0;
}
GP4_IMPL(0x005a7700, FUN_005a7700, "thiscall(ptr[0x10]:{4:nptr[0x20]:{8:ptr[0x20]:{0:u32{=0x005f9a10}, 6:u16[0..3], 8:ptr[0x10]:{0*4/4:nptr[0xb0]:{0x60:u32}}, 0xc:ptr[8]:bytes}}}, u32{=0,1,2,3,4,0x10001,0xffff0003}, ptr[4]:bytes) -> i32")
