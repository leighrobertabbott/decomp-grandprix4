#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005d45b0 {
    uint32_t Vptr00;
};
#pragma pack(pop)

// Scalar deleting destructor: runs the destructor body 0x005d45d0 and, when bit 0 of the argument is
// set, frees the object itself (0x00446a60 = HeapFree on the process heap). Returns the object.
// FUNCTION: GP4 0x005d45b0
Unknown_005d45b0* __fastcall FUN_005d45b0(Unknown_005d45b0* self, void* /*edx*/, uint8_t flags) {
    gp4::thiscall_<0x005d45d0, void>(self);
    if (flags & 1) {
        gp4::cdecl_<0x00446a60, int>(self);
    }
    return self;
}
GP4_IMPL(0x005d45b0, FUN_005d45b0, "thiscall(ptr[0x140]:{0xd0*4/4:nptr[0x20]:{0xc:nptr[0x180]+4:{0:u32[0..3]}}}, u32{=0,1,2,3}) -> u32")
