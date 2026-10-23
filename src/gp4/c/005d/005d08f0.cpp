#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005d08f0 {
    uint8_t Unknown00[0x34];
    void*   Block34;
};
#pragma pack(pop)

// Releases the heap block at +0x34 (0x00446a60 = HeapFree on the process heap) and clears the field;
// a null pointer is left alone. (Element destructor of the 0x7c-byte records 0x005d1dd0 tears down.)
// FUNCTION: GP4 0x005d08f0
void __fastcall FUN_005d08f0(Unknown_005d08f0* self, void* /*edx*/)
{
    if (self->Block34 != 0) {
        gp4::cdecl_<0x00446a60, int>(self->Block34);
        self->Block34 = 0;
    }
}
GP4_IMPL(0x005d08f0, FUN_005d08f0, "thiscall(ptr[0x60]:{0x34:nptr[0x40]:bytes}) -> void")
