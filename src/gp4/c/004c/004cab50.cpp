#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_004cab50 {
    uint8_t Unknown00[4];
    void* Child04;
    uint32_t Value08;
};
#pragma pack(pop)

// Runs the empty routine 0x005ae990, stores the argument at +8 and passes it on to 0x004d6800 on the object at +4
// (`ret 4`).
// FUNCTION: GP4 0x004cab50
void __fastcall FUN_004cab50(Unknown_004cab50* self, void* /*edx*/, uint32_t value) {
    gp4::cdecl_<0x005ae990, void>();
    self->Value08 = value;
    gp4::thiscall_<0x004d6800, void>(self->Child04, value);
}
GP4_IMPL(0x004cab50, FUN_004cab50, "thiscall(ptr[0x20]:{4:ptr[0x268]:{0x234:u32{=0}}}, u32) -> void")
