#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005cbd10 {
    const uint32_t* Vptr00;
};
#pragma pack(pop)

// Constructor: runs the base constructor 0x005cad60 and then overrides the vtable pointer with
// 0x005fa62c. Returns the object.
// FUNCTION: GP4 0x005cbd10
Unknown_005cbd10* __fastcall FUN_005cbd10(Unknown_005cbd10* self, void* /*edx*/)
{
    gp4::thiscall_<0x005cad60, uint32_t>(self);
    self->Vptr00 = GP4_ARRAY(const uint32_t, 0x005fa62c);
    return self;
}
GP4_IMPL(0x005cbd10, FUN_005cbd10, "thiscall(ptr[0x100]:bytes) -> u32")
