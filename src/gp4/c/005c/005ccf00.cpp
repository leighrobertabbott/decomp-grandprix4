#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ccf00 {
    uint8_t Unknown00[0xc];
    void* Buffer0c;
};
#pragma pack(pop)

// Frees the heap block at +0xc (0x00446a60 = HeapFree on the process heap) when it is set, then clears
// the pointer.
// FUNCTION: GP4 0x005ccf00
void __fastcall FUN_005ccf00(Unknown_005ccf00* self, void* /*edx*/) {
    if (self->Buffer0c != nullptr) {
        gp4::cdecl_<0x00446a60, int>(self->Buffer0c);
    }
    self->Buffer0c = nullptr;
}
GP4_IMPL(0x005ccf00, FUN_005ccf00, "thiscall(ptr[0x20]:{0xc:nptr[0x40]:bytes}) -> void")
