#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005bae90 {
    uint8_t Unknown00[8];
    void* Slot08[4];
};
#pragma pack(pop)

// Looks up the pointer in slot `index` of the table at +8 and, when it is not null, asks that list
// (0x005bac20) for the value stored under `key`; returns 0 when the slot is empty (`ret 8`).
// FUNCTION: GP4 0x005bae90
int32_t __fastcall FUN_005bae90(Unknown_005bae90* self, void* /*edx*/, int32_t index, int32_t key) {
    void* list = *(void**)((uint8_t*)self + 8 + index * 4);
    if (list != 0) {
        return gp4::thiscall_<0x005bac20, int32_t>(list, key);
    }
    return 0;
}
GP4_IMPL(0x005bae90, FUN_005bae90,
         "thiscall(ptr[0x20]:{8*4/4:nptr[0x20]:{0x10:nptr[0x20]:{0:nptr[0x20]:{0:u32{=0}, 8:i32, 0x10:u32{=0,1,2,3}}, 8:i32, 0x10:u32{=0,1,2,3}}}}, i32[0..3], i32{=0,1,2,3}) -> i32")
