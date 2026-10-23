#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005d8a70 {
    uint8_t Unknown00[0x108];
    uint32_t Value108;
    uint32_t Value10c;
    uint32_t Value110;
    uint32_t Value114;
};
#pragma pack(pop)

// FUNCTION: GP4 0x005d8a70
uint32_t __fastcall FUN_005d8a70(Unknown_005d8a70* self, void*, uint32_t axis, uint32_t value, uint32_t copy) {
    if (axis == 0) {
        self->Value114 = value;
        if (static_cast<uint8_t>(copy)) self->Value10c = value;
    } else if (axis == 1) {
        self->Value110 = value;
        if (static_cast<uint8_t>(copy)) self->Value108 = value;
    } else {
        return axis;
    }
    return (value & 0xffffff00u) | static_cast<uint8_t>(copy);
}
GP4_IMPL(0x005d8a70, FUN_005d8a70, "thiscall(ptr[0x11c]:bytes, u32{=0,1,2,0xffffffff}, u32, u32{=0,1,256,257}) -> u32")
