#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ab300 {
    uint8_t  Unknown00[0x74];
    uint16_t Word74;
    uint8_t  Unknown76[0x2a];
    uint16_t WordA0;
};
#pragma pack(pop)

// Stores the low word of the argument at +0xa0 and re-sends the word at +0x74 through 0x005ab070 (its
// setter, which stores it at +0x74 again and forwards it to the object at +0x1c). The dword pushed for
// that call keeps the upper 16 bits of edx (`mov dx, [ecx+0x74]; push edx`). Returns 0.
// FUNCTION: GP4 0x005ab300
int32_t __fastcall FUN_005ab300(Unknown_005ab300* self, void* edx, int32_t value)
{
    uint32_t arg = (static_cast<uint32_t>(reinterpret_cast<uintptr_t>(edx)) & 0xffff0000u) | self->Word74;
    self->WordA0 = static_cast<uint16_t>(value);
    gp4::thiscall_<0x005ab070, int>(self, arg);
    return 0;
}
GP4_IMPL(0x005ab300, FUN_005ab300, "thiscall(ptr[0x100]:{0x1c:ptr[0x60]:{0:ptr[0xb0]:{0xa4:u32{=0x005a82a0}}, 0x4c:i32{=0,1,1}}, 0x54:u16, 0x56:u8{=0,1,1}, 0x72:u8{=0,1,1}, 0x74:u16, 0x8d:u8{=0,1}, 0xa0:u16}, i32) -> i32")
