#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005d9210 {
    uint8_t  Unknown00[0x120];
    uint32_t Value120;
    uint32_t Value124;
    uint32_t Value128;
    uint32_t Value12c;
};
#pragma pack(pop)

// Copies the dword +0x120 to +0x124 and the dword +0x128 to +0x12c, then tail-jumps to 0x005cecc0
// (which copies the eight dwords +0x54..+0x73 to +0x74..+0x93).
// FUNCTION: GP4 0x005d9210
void __fastcall FUN_005d9210(Unknown_005d9210* self, void* /*edx*/)
{
    self->Value124 = self->Value120;
    self->Value12c = self->Value128;
    gp4::thiscall_<0x005cecc0, void>(self);
}
GP4_IMPL(0x005d9210, FUN_005d9210, "thiscall(ptr[0x140]:bytes) -> void")
