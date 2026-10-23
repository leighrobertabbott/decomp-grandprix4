#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005b7390 {
    uint8_t Unknown00[0x64c];
    uint32_t Value64c;
    uint32_t Value650;
};
#pragma pack(pop)

// FUNCTION: GP4 0x005b7390
void __fastcall FUN_005b7390(Unknown_005b7390* self, void* /*edx*/, uint32_t first, uint32_t second) {
    self->Value64c = first;
    self->Value650 = second;
}
GP4_IMPL(0x005b7390, FUN_005b7390, "thiscall(ptr[0x65c]:bytes, u32, u32) -> void")
