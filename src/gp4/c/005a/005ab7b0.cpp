#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ab7b0 {
    const uint32_t* Vptr00;
    uint8_t Unknown04[8];
    const uint32_t* Vptr0c;
    uint8_t Unknown10[4];
    uint32_t Value14;
    uint8_t Unknown18[4];
    uint32_t Value1c;
    uint8_t Unknown20[0xe0];
};
#pragma pack(pop)

// Constructor: runs the base constructor 0x005b2210 with the four arguments, then stores the vtable
// pointers 0x005f9c2c (+0) and 0x005f9c24 (+0xc) and clears the dwords at +0x14 and +0x1c.
// Returns the object.
// FUNCTION: GP4 0x005ab7b0
Unknown_005ab7b0* __fastcall FUN_005ab7b0(Unknown_005ab7b0* self, void* /*edx*/, uint32_t a, int32_t b, int32_t c, void* d) {
    gp4::thiscall_<0x005b2210, void>(self, a, b, c, d);
    self->Vptr00 = GP4_ARRAY(const uint32_t, 0x005f9c2c);
    self->Value1c = 0;
    self->Value14 = 0;
    self->Vptr0c = GP4_ARRAY(const uint32_t, 0x005f9c24);
    return self;
}
GP4_IMPL(0x005ab7b0, FUN_005ab7b0, "thiscall(ptr[0x100]:bytes, u32, i32, i32, nptr[0x10]:bytes) -> u32")
