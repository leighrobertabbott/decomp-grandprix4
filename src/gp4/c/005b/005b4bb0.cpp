#include <gp4/gp4.h>

// When the object pointer at 0x00b2dd0c is set, hands `index` to 0x005b7680 on that object (control table lookup
// that fills one of the result slots at +0x684/+0x688/+0x68c and returns its address); returns 0 otherwise.
// FUNCTION: GP4 0x005b4bb0
int32_t __cdecl FUN_005b4bb0(int32_t index) {
    void* object = GP4_GLOBAL(void*, 0x00b2dd0c);
    if (object == nullptr) {
        return 0;
    }
    return gp4::thiscall_<0x005b7680, int32_t>(object, index);
}
GP4_IMPL(0x005b4bb0, FUN_005b4bb0, "cdecl(i32[0..0x38]) -> i32; gfields={0x00b2dd0c:nptr[0x700]:bytes, 0x00b471c4:ptr[0x100]:{0x10*57/4:nptr[0x40]:{0:u32{=0x005fa5b8}, 4:u32{=4,4,5}, 0x20:i32[-1..4], 0x28:nptr[0x20]:u32{=0,1,2,3,4,5,6,7}}}, 0x00b36b0c*8/4:nptr[0x10]:{0:u32{=0,0x12345678}}, 0x00b3ab10:i32[0..40]}")
