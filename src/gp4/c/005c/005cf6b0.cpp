#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005cf6b0 {
    uint8_t Unknown00[0x1c];
    void*   Block1c;
};
#pragma pack(pop)

// Releases the heap block at +0x1c (0x00446a60 = HeapFree on the process heap) when it is set and
// clears the field.
// FUNCTION: GP4 0x005cf6b0
void __fastcall FUN_005cf6b0(Unknown_005cf6b0* self, void* /*edx*/)
{
    if (self->Block1c != 0) {
        gp4::cdecl_<0x00446a60, int>(self->Block1c);
    }
    self->Block1c = 0;
}
GP4_IMPL(0x005cf6b0, FUN_005cf6b0, "thiscall(ptr[0x40]:{0x1c:nptr[0x40]:bytes}) -> void")
