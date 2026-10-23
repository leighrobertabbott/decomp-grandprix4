#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ab320 {
    uint8_t  Unknown00[0x38];
    uint16_t Word38;
    uint8_t  Unknown3a[0x68];
    uint16_t WordA2;
};
#pragma pack(pop)

// Stores the low word of the argument at +0xa2 and re-sends the word at +0x38 through 0x005aad10 (its setter,
// which stores it at +0x38 again and forwards it to the object at +0x1c). The dword pushed for that call keeps
// the upper 16 bits of edx (`mov dx, [ecx+0x38]; push edx`). Returns 0. `ret 4`.
// FUNCTION: GP4 0x005ab320
int32_t __fastcall FUN_005ab320(Unknown_005ab320* self, void* edx, int32_t value) {
    uint32_t arg = (static_cast<uint32_t>(reinterpret_cast<uintptr_t>(edx)) & 0xffff0000u) | self->Word38;
    self->WordA2 = static_cast<uint16_t>(value);
    gp4::thiscall_<0x005aad10, int>(self, arg);
    return 0;
}
GP4_IMPL(0x005ab320, FUN_005ab320, "fastcall(ptr[0x100]:{0x1c:nptr[0x60]:{0:ptr[0xb0]:{0x38:u32{=0x005bc6e0}, 0x9c:u32{=0x005bc6e0}, 0xa0:u32{=0x005bc6e0}}, 0x4c:i32{=0,1,1}}, 0x38:u16, 0x3b:u8{=0,1}, 0x54:u16, 0x56:u8{=0,1,1}, 0x72:u8{=0,1,1}, 0x76:u8{=0,1}, 0xa2:u16}, u32, i32) -> i32")
