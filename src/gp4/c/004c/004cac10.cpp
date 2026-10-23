#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_004cac10 {
    uint8_t Unknown00[4];
    void* Child04;
};
#pragma pack(pop)

// Runs the empty routine 0x005ae990, then tail-calls 0x004d6ae0 on the object at +4 and returns its result.
// FUNCTION: GP4 0x004cac10
int __fastcall FUN_004cac10(Unknown_004cac10* self, void* /*edx*/) {
    gp4::cdecl_<0x005ae990, void>();
    return gp4::thiscall_<0x004d6ae0, int>(self->Child04);
}
GP4_IMPL(0x004cac10, FUN_004cac10, "thiscall(ptr[0x20]:{4:ptr[0x268]:{0x224:u32{=0}, 0x238:u32{=0}, 0x248:u32{=0}}}) -> i32")
