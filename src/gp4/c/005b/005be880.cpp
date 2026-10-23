#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005be880 {
    uint8_t Unknown00[0x180];
    uint32_t Value180;
    uint32_t Value184;
    uint32_t Value188;
    uint32_t Value18c;
    uint8_t Unknown190[0x70];
};
#pragma pack(pop)

// Copies the dwords +0x188 -> +0x18c and +0x180 -> +0x184, then tail-jumps to 0x005cecc0 on the object
// (which copies the eight dwords at +0x54 to +0x74).
// FUNCTION: GP4 0x005be880
void __fastcall FUN_005be880(Unknown_005be880* self, void* /*edx*/) {
    const uint32_t first = self->Value188;
    const uint32_t second = self->Value180;
    self->Value18c = first;
    self->Value184 = second;
    gp4::thiscall_<0x005cecc0, void>(self);
}
GP4_IMPL(0x005be880, FUN_005be880, "thiscall(ptr[0x200]:bytes) -> void")
