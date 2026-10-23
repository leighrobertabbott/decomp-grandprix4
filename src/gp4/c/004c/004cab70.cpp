#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_004cab70 {
    uint8_t Unknown00[4];
    void* Child04;
    uint8_t Unknown08[4];
    uint32_t Value0c;
};
#pragma pack(pop)

// Runs the empty routine 0x005ae990, stores the argument at +0xc and passes it on to 0x004d6ab0 on the
// object at +4 (`ret 4`).
// FUNCTION: GP4 0x004cab70
void __fastcall FUN_004cab70(Unknown_004cab70* self, void* /*edx*/, uint32_t value) {
    gp4::cdecl_<0x005ae990, void>();
    self->Value0c = value;
    gp4::thiscall_<0x004d6ab0, void>(self->Child04, value);
}
GP4_IMPL(0x004cab70, FUN_004cab70, "thiscall(ptr[0x20]:{4:ptr[0x268]:{0x228:nptr[0x40]:{0:ptr[0x20]:{0xc:u32{=0x005ae990}}}}}, u32) -> void")
