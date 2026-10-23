#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005aa470 {
    uint32_t Vptr00;
};
#pragma pack(pop)

// Scalar deleting destructor: runs the destructor body 0x005aa490 and, when bit 0 of the argument is
// set, frees the object itself (0x00446a60 = HeapFree on the process heap). Returns the object.
// FUNCTION: GP4 0x005aa470
Unknown_005aa470* __fastcall FUN_005aa470(Unknown_005aa470* self, void* /*edx*/, uint32_t flags) {
    gp4::thiscall_<0x005aa490, void>(self);
    if ((flags & 1u) != 0u) {
        gp4::cdecl_<0x00446a60, int>(self);
    }
    return self;
}
GP4_IMPL(0x005aa470, FUN_005aa470, "thiscall(ptr[0x100]:{8:u32{=0}, 0x14:u32{=0}, 0x73:u8{=0}}, u32{=0,1,2,3}) -> u32")
