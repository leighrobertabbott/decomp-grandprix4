#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005a9060 {
    uint8_t Unknown00[0xb8];
    uint32_t Value_b8;
    uint32_t Value_bc;
    uint8_t Unknownc0[0xc];
    uint32_t Value_cc;
    uint8_t Unknownd0[4];
    uint32_t Value_d4;
    uint8_t Unknownd8[0x28];
};
#pragma pack(pop)

// Property setter: stores `value` into the field selected by `id` (0 -> +0xb8, 1 -> +0xbc, 5 -> +0xcc,
// 7 -> +0xd4) and returns 0; every other id returns 1.
// FUNCTION: GP4 0x005a9060
int32_t __fastcall FUN_005a9060(Unknown_005a9060* self, void* /*edx*/, uint32_t id, uint32_t value) {
    switch (id) {
    case 0:
        self->Value_b8 = value;
        return 0;
    case 1:
        self->Value_bc = value;
        return 0;
    case 5:
        self->Value_cc = value;
        return 0;
    case 7:
        self->Value_d4 = value;
        return 0;
    default:
        return 1;
    }
}
GP4_IMPL(0x005a9060, FUN_005a9060, "thiscall(ptr[0x100]:bytes, u32{0,1,2,3,4,5,6,7,8,9,10,11,12,0xffffffff}, u32) -> i32")
