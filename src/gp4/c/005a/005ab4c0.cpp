#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ab4c0 {
    const uint32_t* Vptr00;
    uint8_t Unknown04[8];
    const uint32_t* Vptr0c;
    uint8_t Unknown10[8];
    uint32_t Value18;
    uint32_t Value1c;
    uint32_t Value20;
    uint8_t Unknown24[0xdc];
};
#pragma pack(pop)

// Constructor: runs the base constructor 0x005ac6b0 on the object (id, value), constructs the sub-object at
// +0xc with 0x005a7360, stores the vtable pointers 0x005f9c14 (at +0) and 0x005f9c0c (at +0xc), runs the
// record reset 0x005ab600 and clears +0x18, +0x1c and +0x20. Returns the object. The original wraps this
// in a compiler exception frame.
// FUNCTION: GP4 0x005ab4c0
Unknown_005ab4c0* __fastcall FUN_005ab4c0(Unknown_005ab4c0* self, void* /*edx*/, uint32_t id, uint32_t value) {
    gp4::thiscall_<0x005ac6b0, void>(self, id, value);
    gp4::thiscall_<0x005a7360, void>(&self->Vptr0c);
    self->Vptr00 = GP4_ARRAY(const uint32_t, 0x005f9c14);
    self->Vptr0c = GP4_ARRAY(const uint32_t, 0x005f9c0c);
    gp4::Regs c{};
    c.ecx = reinterpret_cast<uint32_t>(self);
    gp4::call_regs(0x005ab600, c);
    self->Value1c = 0;
    self->Value18 = 0;
    self->Value20 = 0;
    return self;
}
GP4_IMPL(0x005ab4c0, FUN_005ab4c0, "thiscall(ptr[0x100]:bytes, i32, i32) -> u32")
