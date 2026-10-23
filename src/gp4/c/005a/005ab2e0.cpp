#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ab2e0 {
    uint8_t Unknown00[0x58];
    uint32_t Value58;
    uint8_t Unknown5c[0x40];
    int32_t Value9c;
    uint8_t UnknownA0[0x60];
};
#pragma pack(pop)

// Stores the argument at +0x9c (the scale 0x005aada0 reads), then re-sends the value at +0x58 through 0x005aada0
// (loaded before the store). Returns 0.
// FUNCTION: GP4 0x005ab2e0
int32_t __fastcall FUN_005ab2e0(Unknown_005ab2e0* self, void* /*edx*/, int32_t value) {
    const uint32_t current = self->Value58;
    self->Value9c = value;
    gp4::thiscall_<0x005aada0, int>(self, current);
    return 0;
}
GP4_IMPL(0x005ab2e0, FUN_005ab2e0, "thiscall(ptr[0x100]:{0x1c:ptr[0x100]:{0:ptr[0xa0]:{0x8c:u32{=0x005bc6e0,0x005a82a0}, 0x90:u32{=0x005bc6e0,0x005a82a0}}}, 0x54:u16, 0x56:u8{=0,1,1}, 0x58:u32{0,1,2,3,100,0x10001,0xffff0003,0xffffffff}, 0x72:u8{=0,1}, 0x76:u8{=0,1}}, u32{0x3f800000,0x40000000,0xbf800000,0,0x3e800000,0x41200000}) -> i32")
