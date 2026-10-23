#include <gp4/gp4.h>

typedef int32_t (__thiscall* Unknown_005ac770_Method)(void*, uint32_t, uint32_t*, uint32_t**);

// The third virtual argument points to the wrapper's second argument slot.
// FUNCTION: GP4 0x005ac770
int32_t __fastcall FUN_005ac770(void* self, void* /*edx*/, uint32_t index, uint32_t* out) {
    Unknown_005ac770_Method method = (*(Unknown_005ac770_Method**)self)[2];
    return method(self, index, out, &out);
}
GP4_IMPL(0x005ac770, FUN_005ac770, "thiscall(ptr[0x20]:{0:u32{=0x005f9c4c}, 4:u16, 6:u16[0..8], 8:ptr[0x40]:bytes, 0xc:ptr[0x20]:bytes}, u32{=0,1,2,3,4,5,6,7,8,9,0x10001,0xffff0008}, ptr[8]:bytes) -> i32")
