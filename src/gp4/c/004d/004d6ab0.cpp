#include <gp4/gp4.h>

struct Unknown_004d6ab0_Child;
typedef void(__fastcall* Unknown_004d6ab0_Slot3)(Unknown_004d6ab0_Child* self, void* edx);

#pragma pack(push, 1)
struct Unknown_004d6ab0_Child {
    const Unknown_004d6ab0_Slot3* Vtable00;
};
struct Unknown_004d6ab0 {
    uint8_t Unknown00[0x228];
    Unknown_004d6ab0_Child* Child228;
    uint8_t Unknown22c[0x30];
    uint32_t Value25c;
};
#pragma pack(pop)

// Stores the argument at +0x25c, runs the empty routine 0x005ae990 and, when the object at +0x228 is set,
// calls its virtual method 3 (vtable +0xc, no arguments) (`ret 4`).
// FUNCTION: GP4 0x004d6ab0
void __fastcall FUN_004d6ab0(Unknown_004d6ab0* self, void* /*edx*/, uint32_t value) {
    self->Value25c = value;
    gp4::cdecl_<0x005ae990, void>();
    Unknown_004d6ab0_Child* child = self->Child228;
    if (child != nullptr) {
        child->Vtable00[3](child, nullptr);
    }
}
GP4_IMPL(0x004d6ab0, FUN_004d6ab0, "thiscall(ptr[0x268]:{0x228:nptr[0x40]:{0:ptr[0x20]:{0xc:u32{=0x005ae990}}}}, u32) -> void")
