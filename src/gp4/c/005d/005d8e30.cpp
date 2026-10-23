#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005d8e30 {
    uint32_t Vptr00;
    uint8_t Unknown04[0xdc];
    uint8_t Member0e0[1];
};
#pragma pack(pop)

// Destructor body: stores the class's vtable pointer (0x005faacc), runs the (empty) destructor
// 0x005ae990 of the member at +0xe0, then the base destructor 0x005ce1a0. (The SEH frame the compiler
// builds around the two calls is not reproduced.)
// FUNCTION: GP4 0x005d8e30
void __fastcall FUN_005d8e30(Unknown_005d8e30* self, void* /*edx*/) {
    self->Vptr00 = 0x005faacc;
    gp4::thiscall_<0x005ae990, void>(self->Member0e0);
    gp4::thiscall_<0x005ce1a0, void>(self);
}
GP4_IMPL(0x005d8e30, FUN_005d8e30, "thiscall(ptr[0xf0]:{0xd0*4/4:nptr[0x20]:{0xc:nptr[0x180]+4:{0:u32[0..3]}}}) -> void")
