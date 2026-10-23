#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ac720 {
    uint32_t Vptr00;
};
#pragma pack(pop)

// Scalar deleting destructor: runs the destructor body 0x005ac740 and, when bit 0 of the argument is
// set, frees the object itself (0x00446a60 = HeapFree on the process heap). Returns the object.
// FUNCTION: GP4 0x005ac720
Unknown_005ac720* __fastcall FUN_005ac720(Unknown_005ac720* self, void* /*edx*/, uint32_t flags)
{
    gp4::thiscall_<0x005ac740, void>(self);
    if ((flags & 1u) != 0u) {
        gp4::cdecl_<0x00446a60, int>(self);
    }
    return self;
}
GP4_IMPL(0x005ac720, FUN_005ac720, "thiscall(ptr[0x100]:bytes, u32{=0,1,2,3}) -> u32")
