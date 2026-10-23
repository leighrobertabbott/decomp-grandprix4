#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ab660 {
    const uint32_t* Vptr00;
    uint8_t Unknown04[8];
    const uint32_t* Vptr0c;
    uint32_t Value10;
    uint8_t Unknown14[0xec];
};
#pragma pack(pop)

// Constructor: runs the base constructor 0x005ac6b0 on the object (id, value), constructs the
// sub-object at +0xc with 0x005a7360, then stores the vtable pointers 0x005f9c18 (at +0) and
// 0x005f9c1c (at +0xc) and clears +0x10. Returns the object. The original wraps this in a compiler
// exception frame.
// FUNCTION: GP4 0x005ab660
Unknown_005ab660* __fastcall FUN_005ab660(Unknown_005ab660* self, void* /*edx*/, uint32_t id, uint32_t value) {
    gp4::thiscall_<0x005ac6b0, void>(self, id, value);
    gp4::thiscall_<0x005a7360, void>(&self->Vptr0c);
    self->Vptr0c = GP4_ARRAY(const uint32_t, 0x005f9c1c);
    self->Vptr00 = GP4_ARRAY(const uint32_t, 0x005f9c18);
    self->Value10 = 0;
    return self;
}
GP4_IMPL(0x005ab660, FUN_005ab660, "thiscall(ptr[0x100]:bytes, i32, i32) -> u32")
