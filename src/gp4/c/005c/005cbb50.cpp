#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005cbb50 {
    uint8_t Unknown00[0x24];
    int32_t Index24;
    const uint32_t* Entries28;
};
#pragma pack(pop)

// FUNCTION: GP4 0x005cbb50
uint32_t __fastcall FUN_005cbb50(const Unknown_005cbb50* self, void* /*edx*/) {
    return self->Entries28[self->Index24];
}
GP4_IMPL(0x005cbb50, FUN_005cbb50, "thiscall(ptr[0x30]:{*bytes, 0x24:i32[0..15], 0x28:ptr[0x40]:bytes}) -> u32")
