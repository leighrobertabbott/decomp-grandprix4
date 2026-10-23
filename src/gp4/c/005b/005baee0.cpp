#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Table_005baee0 { uint8_t Unknown00[8]; void* Slot08[4]; };
#pragma pack(pop)

// Looks up the pointer in slot `index` of the table at +8 and, when it is non-null, returns the result
// of the node-list check 0x005bad50 on it (a flag in al); 0 otherwise (`ret 4`).
// FUNCTION: GP4 0x005baee0
uint8_t __fastcall FUN_005baee0(Table_005baee0* self, void* /*edx*/, int32_t index) {
    void* entry = *(void**)((uint8_t*)self + 8 + index * 4);
    if (entry != 0) {
        return gp4::thiscall_<0x005bad50, uint8_t>(entry);
    }
    return 0;
}
GP4_IMPL(0x005baee0, FUN_005baee0, "thiscall(ptr[0x18]:{8*4/4:nptr[0x20]:{0x10:nptr[0x20]:{0:nptr[0x20]:{0:nptr[0x20]:{0:u32{=0}, 8:u32[0..255]}, 8:u32[0..255]}, 8:u32[0..255]}}}, i32[0..3]) -> u8; gfields={0x00b304d4*256/1:u8{=0,1}}")
