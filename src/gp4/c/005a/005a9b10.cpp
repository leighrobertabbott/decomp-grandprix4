#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005a9b10 {
    uint8_t Unknown00[0x14];
    const uint32_t* Table14;
    uint8_t Unknown18[0x28];
    int32_t State40;
};
#pragma pack(pop)

// Returns 1 when the state at +0x40 is 2 and entry (id & 0xffff) of the dword table at +0x14 is zero,
// else 0 (`ret 0x10`: three more arguments are not used).
// FUNCTION: GP4 0x005a9b10
int32_t __fastcall FUN_005a9b10(const Unknown_005a9b10* self, void* /*edx*/, uint32_t id, int32_t /*unused1*/, int32_t /*unused2*/, int32_t /*unused3*/) {
    if (self->State40 == 2 && self->Table14[id & 0xffff] == 0) {
        return 1;
    }
    return 0;
}
GP4_IMPL(0x005a9b10, FUN_005a9b10, "thiscall(ptr[0x48]:{0x14:ptr[0x40]:u32{0,1}, 0x40:u32{=1,2,2,3}}, i32[0..15], i32, i32, i32) -> i32")
