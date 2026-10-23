#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005bfc20 { uint8_t Unknown00[0x5d8]; int32_t Value5d8; uint8_t Unknown5dc[0x24]; };
#pragma pack(pop)

// Calls 0x005bf820 on the same object with the dword at +0x5d8 as its argument.
// FUNCTION: GP4 0x005bfc20
void __fastcall FUN_005bfc20(Unknown_005bfc20* self, void* /*edx*/) {
    gp4::thiscall_<0x005bf820, void>(self, self->Value5d8);
}
GP4_IMPL(0x005bfc20, FUN_005bfc20, "thiscall(ptr[0x600]:{0x5d8:i32{=0,1,2,3}, 0x14c:nptr[0x30]:{0:i32{=0,1,2,3}, 0x14:i32, 0x18:i32}, 0x170:nptr[0x30]:{0:i32{=0,1,2,3}, 0x14:i32, 0x18:i32, 0x20:nptr[0x30]:{0:i32{=0,1,2,3}, 0x14:i32, 0x18:i32, 0x20:nptr[0x30]:{0:i32{=0,1,2,3}, 0x14:i32, 0x18:i32}}}, 0x174:nptr[0x30]:{0:i32{=0,1,2,3}, 0xc:u8{=0,1}, 0x14:ptr[0x10]:{8:u8}, 0x18:nptr[0x30]:{0:i32{=0,1,2,3}, 0xc:u8{=0,1}, 0x14:ptr[0x10]:{8:u8}, 0x18:nptr[0x30]:{0:i32{=0,1,2,3}, 0xc:u8{=0,1}, 0x14:ptr[0x10]:{8:u8}}}}}) -> void")
