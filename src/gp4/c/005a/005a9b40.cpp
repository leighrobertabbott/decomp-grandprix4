#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005a9b40 {
    uint8_t Unknown00[0x14];
    const int32_t* Table14;
    uint8_t Unknown18[0x34];
    int32_t Mode4c;
};
#pragma pack(pop)

// Returns 1 when the object's mode (+0x4c) is 1 and the entry of the table at +0x14 selected by the
// low 16 bits of the first argument is zero; otherwise 0. The other three stack arguments are unused.
// FUNCTION: GP4 0x005a9b40
int32_t __fastcall FUN_005a9b40(Unknown_005a9b40* self, void* /*edx*/, uint32_t index, int32_t /*unused1*/,
                                int32_t /*unused2*/, int32_t /*unused3*/) {
    if (self->Mode4c != 1 || self->Table14[index & 0xffff] != 0) {
        return 0;
    }
    return 1;
}
GP4_IMPL(0x005a9b40, FUN_005a9b40,
         "thiscall(ptr[0x58]:{0x4c:i32{=0,1,2}, 0x14:ptr[0x40]:u32{=0,1}}, u32{=0,1,2,3,0x10000,0x10001,0x20002,0x30003}, i32, i32, i32) -> i32")
