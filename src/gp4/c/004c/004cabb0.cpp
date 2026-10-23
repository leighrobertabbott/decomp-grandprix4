#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_004cabb0 {
    uint8_t Unknown00[4];
    void* Child04;
};
#pragma pack(pop)

// Runs the empty routine 0x005ae990, then tail-calls 0x004d66d0 on the object at +4 and returns its result.
// FUNCTION: GP4 0x004cabb0
int __fastcall FUN_004cabb0(Unknown_004cabb0* self, void* /*edx*/) {
    gp4::cdecl_<0x005ae990, void>();
    return gp4::thiscall_<0x004d66d0, int>(self->Child04);
}
GP4_IMPL(0x004cabb0, FUN_004cabb0, "thiscall(ptr[0x20]:{4:ptr[0x268]:{0:ptr[0x20]:{4:u32{=0x005ae990}, 8:u32{=0x005ae990}}}}) -> i32")
