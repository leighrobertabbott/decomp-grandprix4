#include <gp4/gp4.h>

struct Object_00509fa0;
typedef void(__thiscall* Object_00509fa0_Slot11)(Object_00509fa0* self);

#pragma pack(push, 1)
struct Object_00509fa0 { Object_00509fa0_Slot11* Vtable00; };
#pragma pack(pop)

// Sets the flag at 0x00b1d3e4 if it is clear, then, if the audio data transfer object at 0x00b1d3dc
// (vtable 0x5f0d78) is set, calls its virtual slot 11 (vtable +0x2c, no arguments); returns 1.
// FUNCTION: GP4 0x00509fa0
uint8_t __cdecl FUN_00509fa0() {
    if (GP4_GLOBAL(int32_t, 0x00b1d3e4) == 0) {
        GP4_GLOBAL(int32_t, 0x00b1d3e4) = 1;
    }
    Object_00509fa0* obj = GP4_GLOBAL(Object_00509fa0*, 0x00b1d3dc);
    if (obj != nullptr) {
        obj->Vtable00[11](obj);
    }
    return 1;
}
GP4_IMPL(0x00509fa0, FUN_00509fa0, "cdecl() -> u8; globals=fuzz:i32; gfields={0x00b1d3dc:nptr[0x17d8]:layout=owner_004cb890, 0x00b1d3e4:u32{=0,1}}")
