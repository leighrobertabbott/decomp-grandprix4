#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005b8bc0 { void* Buffer00; };
#pragma pack(pop)

// Frees the heap block whose pointer is stored at +0 (through 0x00446a60) and clears the pointer.
// A null pointer does nothing.
// FUNCTION: GP4 0x005b8bc0
void __fastcall FUN_005b8bc0(Unknown_005b8bc0* self, void* /*edx*/) {
    if (self->Buffer00 != 0) {
        gp4::cdecl_<0x00446a60, int>(self->Buffer00);
        self->Buffer00 = 0;
    }
}
GP4_IMPL(0x005b8bc0, FUN_005b8bc0, "thiscall(ptr[0x10]:{0:u32{=0,0x12345678,0x0a000000}}) -> void")
