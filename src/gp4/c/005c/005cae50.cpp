#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005cae50 {
    const uint32_t* Vptr00;
    uint8_t Unknown04[0x14];
    uint32_t Value18;
    uint32_t Value1c;
    uint32_t Value20;
};
#pragma pack(pop)

// Constructor: runs the base constructor 0x005cad60, stores the vtable pointer 0x005fa3e8 and zeroes
// the dwords +0x18, +0x1c and +0x20. Returns the object.
// FUNCTION: GP4 0x005cae50
Unknown_005cae50* __fastcall FUN_005cae50(Unknown_005cae50* self, void* /*edx*/)
{
    gp4::thiscall_<0x005cad60, uint32_t>(self);
    self->Vptr00 = GP4_ARRAY(const uint32_t, 0x005fa3e8);
    self->Value18 = 0;
    self->Value1c = 0;
    self->Value20 = 0;
    return self;
}
GP4_IMPL(0x005cae50, FUN_005cae50, "thiscall(ptr[0x100]:bytes) -> u32")
