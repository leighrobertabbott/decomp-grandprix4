#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005a79d0 {
    uint8_t Unknown00[4];
    void* Inner04;
};
#pragma pack(pop)

// Forwards its argument to 0x005b1b70 on the object at +4 (a tail `jmp` with the same stack argument and
// `ret 4`); returns 0 without calling when there is no such object.
// FUNCTION: GP4 0x005a79d0
int32_t __fastcall FUN_005a79d0(Unknown_005a79d0* self, void* /*edx*/, int32_t index) {
    if (self->Inner04 == nullptr) {
        return 0;
    }
    return gp4::thiscall_<0x005b1b70, int32_t>(self->Inner04, index);
}
GP4_IMPL(0x005a79d0, FUN_005a79d0, "thiscall(ptr[0x20]:{4:nptr[0x20]:{8:ptr[0x18]:{0:u32{=0x005f9a10}, 4:u16[0..8], 6:u16[0..8], 8:ptr[0x40]:bytes, 0xc:ptr[0x20]:bytes}}}, i32{=0,1,2,3,4,5,6,7,8,9,-1,0x10001,0x20003}) -> i32")
