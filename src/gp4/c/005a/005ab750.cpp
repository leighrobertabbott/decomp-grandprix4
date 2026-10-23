#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ab750 {
    uint8_t Unknown00[0x14];
    void* Object14;
};
#pragma pack(pop)

// Asks the object at +0x14 (via 0x005ac770, thiscall with (index, &out)) for the entry `index` and returns
// the value it stores through the pointer (starts at 0).
// FUNCTION: GP4 0x005ab750
int32_t __fastcall FUN_005ab750(Unknown_005ab750* self, void* /*edx*/, uint32_t index) {
    uint32_t out = 0;
    gp4::thiscall_<0x005ac770, int32_t>(self->Object14, index, &out);
    return static_cast<int32_t>(out);
}
GP4_IMPL(0x005ab750, FUN_005ab750, "thiscall(ptr[0x20]:{0x14:ptr[0x20]:{0:u32{=0x005f9c4c}, 4:u16, 6:u16[0..8], 8:ptr[0x40]:bytes, 0xc:ptr[0x20]:bytes}}, u32{=0,1,2,3,4,5,6,7,8,9,0x10001,0xffff0008}) -> i32")
