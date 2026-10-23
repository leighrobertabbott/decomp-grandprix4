#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005a7b40 {
    const uint32_t* Vptr00;
    uint8_t Unknown04[4];
    void* Buffer08;
    void* Buffer0c;
};
#pragma pack(pop)

// Destructor body: stores the vtable pointer 0x005f9a10, then frees the two heap blocks at +8 and +0xc
// (0x00446a60 = HeapFree on the process heap).
// FUNCTION: GP4 0x005a7b40
void __fastcall FUN_005a7b40(Unknown_005a7b40* self, void* /*edx*/) {
    self->Vptr00 = GP4_ARRAY(const uint32_t, 0x005f9a10);
    gp4::cdecl_<0x00446a60, int>(self->Buffer08);
    gp4::cdecl_<0x00446a60, int>(self->Buffer0c);
}
GP4_IMPL(0x005a7b40, FUN_005a7b40, "thiscall(ptr[0x20]:{8:ptr[0x40]:bytes, 0xc:ptr[0x40]:bytes}) -> void")
