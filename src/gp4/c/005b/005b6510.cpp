#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005b6510_Value {
    uint8_t Unknown00[0x20];
    uint32_t Value20;
};
struct Unknown_005b6510 {
    uint8_t Unknown00[8];
    const Unknown_005b6510_Value* Object08;
};
#pragma pack(pop)

// FUNCTION: GP4 0x005b6510
uint32_t __fastcall FUN_005b6510(const Unknown_005b6510* self, void* /*edx*/) {
    return self->Object08 ? self->Object08->Value20 : 0;
}
GP4_IMPL(0x005b6510, FUN_005b6510, "thiscall(ptr[0x10]:{*bytes, 8:nptr[0x30]:bytes}) -> u32")
