#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005d45d0 {
    uint32_t Vptr00;
    uint8_t Unknown04[0xe0 - 4];
    uint8_t Member0e0[0x40];
    uint8_t Member120[0x10];
};
#pragma pack(pop)

// Destructor body: stores the vtable pointer 0x005fa8cc, runs the (empty) destructor 0x005ae990 on the members at
// +0x120 and +0xe0, then the base destructor body 0x005ce1a0. (The SEH frame the compiler builds around the calls is
// not reproduced.)
// FUNCTION: GP4 0x005d45d0
void __fastcall FUN_005d45d0(Unknown_005d45d0* self, void* /*edx*/) {
    self->Vptr00 = 0x005fa8cc;
    gp4::thiscall_<0x005ae990, void>(self->Member120);
    gp4::thiscall_<0x005ae990, void>(self->Member0e0);
    gp4::thiscall_<0x005ce1a0, void>(self);
}
GP4_IMPL(0x005d45d0, FUN_005d45d0, "thiscall(ptr[0x140]:{0xd0*4/4:nptr[0x20]:{0xc:nptr[0x180]+4:{0:u32[0..3]}}}) -> void")
