#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ac6b0 {
    const uint32_t* Vptr00;
    uint16_t Value04;
    uint16_t Unknown06;
    uint32_t Value08;
};
#pragma pack(pop)

// Constructor: stores the vtable pointer 0x005f9c48 at +0, the low word of the first argument at +4
// and the second argument at +8. Returns the object.
// FUNCTION: GP4 0x005ac6b0
Unknown_005ac6b0* __fastcall FUN_005ac6b0(Unknown_005ac6b0* self, void* /*edx*/, uint32_t id, uint32_t value) {
    self->Vptr00 = GP4_ARRAY(const uint32_t, 0x005f9c48);
    self->Value08 = value;
    self->Value04 = static_cast<uint16_t>(id);
    return self;
}
GP4_IMPL(0x005ac6b0, FUN_005ac6b0, "thiscall(ptr[0x10]:bytes, i32, i32) -> u32")
