#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005bb230 {
    uint8_t Unknown00[4];
    uint8_t* Child04;
};
#pragma pack(pop)

// When the object pointer at +4 is set, hands the argument to 0x005ccf40 on the sub-object at that pointer + 4 and
// returns what that leaves in eax; returns 0 (the null pointer) otherwise.
// FUNCTION: GP4 0x005bb230
int32_t __fastcall FUN_005bb230(Unknown_005bb230* self, void* /*edx*/, int32_t arg) {
    if (self->Child04 == nullptr) {
        return 0;
    }
    return gp4::thiscall_<0x005ccf40, int32_t>(self->Child04 + 4, arg);
}
GP4_IMPL(0x005bb230, FUN_005bb230, "thiscall(ptr[0x20]:{4:nptr[0x40]:bytes}, i32[1..0x38]) -> i32; gfields={0x00b471c4:ptr[0x100]:{0x10*57/4:ptr[0x40]:{0:u32{=0x005fa5b8}, 4:u32{=4,4,5}, 0x20:i32[-1..4], 0x28:ptr[0x20]:u32{=0,1,2,3,4,5,6,7}}}}")
