#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005b8180 {
    uint8_t  Unknown00[0x210];
    uint8_t* Records210;
};
#pragma pack(pop)

// Record table at +0x210 (stride 0x2c): returns the dword at record[index] - 0x24.
// FUNCTION: GP4 0x005b8180
int32_t __fastcall FUN_005b8180(Unknown_005b8180* self, void* /*edx*/, int32_t index)
{
    return *(int32_t*)(self->Records210 + index * 0x2c - 0x24);
}
GP4_IMPL(0x005b8180, FUN_005b8180, "thiscall(ptr[0x218]:{0x210:ptr[0x300]+0x80:bytes}, i32[-2..5]) -> i32")
