#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ab6f0 {
    uint32_t Vptr00;
    uint8_t Unknown04[8];
    uint32_t Vptr0c;
    uint8_t Unknown10[0xf0];
};
#pragma pack(pop)

// Destructor body: stores the vtable pointers 0x005f9c18 (+0) and 0x005f9c1c (+0xc, a secondary base),
// runs the destructor of the +0xc sub-object (0x005a7390) and then the base destructor 0x005ac6f0.
// (The SEH frame the compiler builds around the calls is not reproduced.)
// FUNCTION: GP4 0x005ab6f0
void __fastcall FUN_005ab6f0(Unknown_005ab6f0* self, void* /*edx*/) {
    self->Vptr00 = 0x005f9c18;
    self->Vptr0c = 0x005f9c1c;
    gp4::thiscall_<0x005a7390, void>(&self->Vptr0c);
    gp4::thiscall_<0x005ac6f0, void>(self);
}
GP4_IMPL(0x005ab6f0, FUN_005ab6f0, "thiscall(ptr[0x100]:bytes) -> void")
