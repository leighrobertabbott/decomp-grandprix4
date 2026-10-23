#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005d8500 {
    uint8_t  Unknown00[0x108];
    uint32_t Value108;
    uint32_t Value10c;
    uint32_t Value110;
    uint32_t Value114;
};
#pragma pack(pop)

// Copies the dword pair +0x108/+0x10c to +0x110/+0x114 and then tail-jumps to 0x005cecc0 (which copies
// the eight dwords +0x54..+0x73 to +0x74..+0x93).
// FUNCTION: GP4 0x005d8500
void __fastcall FUN_005d8500(Unknown_005d8500* self, void* /*edx*/)
{
    self->Value110 = self->Value108;
    self->Value114 = self->Value10c;
    gp4::thiscall_<0x005cecc0, void>(self);
}
GP4_IMPL(0x005d8500, FUN_005d8500, "thiscall(ptr[0x120]:bytes) -> void")
