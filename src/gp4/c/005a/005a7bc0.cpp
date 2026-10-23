#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005a7bc0 {
    uint8_t Unknown00[4];
    uint16_t Count04;
    uint16_t Capacity06;
    uint32_t* Values08;
    uint16_t* Tags0c;
};
#pragma pack(pop)

// Stores `value` and the low word of `tag` in slot `index` (low word) of the two parallel tables at +8 and
// +0xc, then refreshes the used-slot count at +4 with 0x005a7cf0 and returns 0. Returns 3 without
// storing when the slot index is not below the capacity at +6 (the setter of the getter 0x005a7c10).
// FUNCTION: GP4 0x005a7bc0
int32_t __fastcall FUN_005a7bc0(Unknown_005a7bc0* self, void* /*edx*/, uint32_t value, uint32_t tag, uint32_t index) {
    const uint16_t slot = static_cast<uint16_t>(index);
    if (slot >= self->Capacity06) {
        return 3;
    }
    self->Values08[slot] = value;
    self->Tags0c[slot] = static_cast<uint16_t>(tag);
    self->Count04 = static_cast<uint16_t>(gp4::thiscall_<0x005a7cf0, int32_t>(self));
    return 0;
}
GP4_IMPL(0x005a7bc0, FUN_005a7bc0, "thiscall(ptr[0x18]:{*bytes, 6:u16[0..8], 8:ptr[0x40]:u32{0,1,2,0xffffffff}, 0xc:ptr[0x20]:bytes}, u32{0,1,2,0xffffffff}, u32, u32{=0,1,2,3,4,5,6,7,8,9,0xffff,0x10001,0x20003}) -> i32")
