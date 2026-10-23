#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005b77b0 { uint8_t Unknown00[4]; int32_t Kind04; uint8_t Unknown08[0x38]; };
#pragma pack(pop)

// Looks the index up in the table object at 0x00b471c4 (0x005bcd00); when it yields an entry of kind 4, releases it
// through 0x005cbb60 and returns 1, else returns 0 (`ret 4`).
// FUNCTION: GP4 0x005b77b0
uint8_t __stdcall FUN_005b77b0(uint32_t index) {
    Unknown_005b77b0* entry = gp4::thiscall_<0x005bcd00, Unknown_005b77b0*>(GP4_GLOBAL(void*, 0x00b471c4), index);
    if (entry != nullptr && entry->Kind04 == 4) {
        gp4::thiscall_<0x005cbb60, void>(entry);
        return 1;
    }
    return 0;
}
GP4_IMPL(0x005b77b0, FUN_005b77b0, "stdcall(i32[0..0x38]) -> u8; gfields={0x00b471c4:ptr[0x100]:{0x10*57/4:nptr[0x40]:{0:u32{=0x005fa5b8}, 4:u32{=4,4,5}, 0x20:i32[-1..4], 0x28:nptr[0x20]:u32{=0,1,2,3,4,5,6,7}}}, 0x00b36b0c*8/4:nptr[0x10]:{0:u32{=0,0x12345678}}, 0x00b3ab10:i32[0..40]}")
