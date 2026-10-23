#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005b78d0_Object { uint8_t Unknown00[0x30]; int32_t State30; };
#pragma pack(pop)

// Looks up the object with the given index in the pointer table at 0x00b3d52c and returns the dword at
// +0x30 of it (0 when the slot is empty); an index above 0xffff returns 0x11.
// FUNCTION: GP4 0x005b78d0
int32_t __stdcall FUN_005b78d0(uint32_t index) {
    if ((index & 0xffff0000) != 0) {
        return 0x11;
    }
    const Unknown_005b78d0_Object* object = GP4_ARRAY(Unknown_005b78d0_Object*, 0x00b3d52c)[index];
    if (object != nullptr) {
        return object->State30;
    }
    return 0;
}
GP4_IMPL(0x005b78d0, FUN_005b78d0, "stdcall(u32{=0,1,2,3,0x10000,0x20000,0x80000000,0xffff0000}) -> i32; gfields={0x00b3d52c*4/4:nptr[0x40]:{0x30:i32{=0,5,0x11}}}")
