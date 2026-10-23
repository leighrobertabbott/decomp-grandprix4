#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Target_005c2390 { uint8_t Unknown00[0x28]; int32_t Id28; uint8_t Unknown2c[0x14]; };
struct Unknown_005c2390 { uint8_t Unknown00[0x1c]; const Target_005c2390* Target1c; uint8_t Unknown20[0x20]; };
#pragma pack(pop)

// When the object at +0x1c is set and its id (+0x28) equals the argument, runs 0x005c2010 on this object
// (which detaches that target). `ret 4`.
// FUNCTION: GP4 0x005c2390
void __fastcall FUN_005c2390(const Unknown_005c2390* self, void* /*edx*/, int32_t id) {
    if (self->Target1c != nullptr && self->Target1c->Id28 == id) {
        gp4::thiscall_<0x005c2010, void>(self);
    }
}
GP4_IMPL(0x005c2390, FUN_005c2390, "thiscall(ptr[0x40]:{0x1c:nptr[0x200]:{0:ptr[0x80]:{0x60:u32{=0x005ba060}}, 0x28:u32{=0,1,2}, 0x30:u32{=3,4,5}}}, i32{=0,1,2})-> void")
