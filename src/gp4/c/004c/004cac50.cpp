#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_004cac50 {
    uint8_t Unknown00[4];
    void* Child04;
};
#pragma pack(pop)

// Runs the empty routine 0x005ae990, then tail-jumps to 0x004d67a0 on the object at +4.
// FUNCTION: GP4 0x004cac50
void __fastcall FUN_004cac50(Unknown_004cac50* self, void* /*edx*/) {
    gp4::cdecl_<0x005ae990, void>();
    gp4::thiscall_<0x004d67a0, void>(self->Child04);
}
GP4_IMPL(0x004cac50, FUN_004cac50, "thiscall(ptr[0x20]:{4:ptr[0x268]:{6:u16{=0,0xf,0x10,0x11}, 8:u8{=0,1}, 0x228:nptr[0x100]:{0x6c:u32{=0}}, 0x238:nptr[0x20]:{0:ptr[0x160]:{0x58:u32{=0x005ae990}, 0x148:u32{=0x005ae990}}}}}) -> void")
