#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ba060 {
    uint8_t Unknown00[0x28];
    uint32_t Value28;
    uint32_t Value2C;
    uint32_t Value30;
    uint32_t Value34;
};
#pragma pack(pop)

// Stores its four stack arguments into the dwords at +0x28, +0x2c, +0x30 and +0x34 of the object
// (`ret 0x10`).
// FUNCTION: GP4 0x005ba060
void __fastcall FUN_005ba060(Unknown_005ba060* self, void* /*edx*/, uint32_t first, uint32_t second, uint32_t third, uint32_t fourth) {
    self->Value28 = first;
    self->Value2C = second;
    self->Value30 = third;
    self->Value34 = fourth;
}
GP4_IMPL(0x005ba060, FUN_005ba060, "thiscall(ptr[0x40]:bytes, i32, i32, i32, i32) -> void")
