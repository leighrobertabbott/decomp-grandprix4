#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Object_0044e740 { const void* Vptr00; };
#pragma pack(pop)

// Constructor-like routine: stores the vtable pointer 0x005f0d3c at +0.
// FUNCTION: GP4 0x004cadd0
void __fastcall FUN_004cadd0(Object_0044e740* self, void* /*edx*/) {
    self->Vptr00 = GP4_ARRAY(const uint32_t, 0x005f0d3c);
}
GP4_IMPL(0x004cadd0, FUN_004cadd0, "thiscall(ptr[0x10]:bytes) -> void")
