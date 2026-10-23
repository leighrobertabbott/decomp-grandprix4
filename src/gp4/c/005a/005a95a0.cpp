#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005a95a0 { uint8_t Unknown00[0x14]; uint32_t* Slots14; uint8_t Unknown18[0xe8]; };
#pragma pack(pop)

// Clears slot (index & 0xffff) of the dword table at +0x14 and returns 0 (`ret 4`).
// FUNCTION: GP4 0x005a95a0
int32_t __fastcall FUN_005a95a0(Unknown_005a95a0* self, void* /*edx*/, uint32_t index) {
    self->Slots14[index & 0xffff] = 0;
    return 0;
}
GP4_IMPL(0x005a95a0, FUN_005a95a0, "thiscall(ptr[0x20]:{0x14:ptr[0x40]:bytes}, u32{=0,1,5,15,0x10003,0x2000f,0xfff10002}) -> i32")
