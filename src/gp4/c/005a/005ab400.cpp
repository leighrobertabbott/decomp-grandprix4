#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ab400 {
    uint8_t Unknown00[0x8d];
    uint8_t Byte8d;
    uint8_t Byte8e;
};
#pragma pack(pop)

// When the byte at +0x8e is 1 stores the low byte of the argument at +0x8d and returns 0; any other
// value of +0x8e returns 1 and stores nothing.
// FUNCTION: GP4 0x005ab400
int32_t __fastcall FUN_005ab400(Unknown_005ab400* self, void* /*edx*/, uint32_t value)
{
    if (self->Byte8e != 1) {
        return 1;
    }
    self->Byte8d = static_cast<uint8_t>(value);
    return 0;
}
GP4_IMPL(0x005ab400, FUN_005ab400, "thiscall(ptr[0x100]:{*bytes, 0x8e:u8{=0,1,1,2}}, i32) -> i32")
