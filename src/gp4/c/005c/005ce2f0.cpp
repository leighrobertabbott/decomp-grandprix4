#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005ce2f0 {
    uint8_t Unknown00[0xd0];
    void* Members[4];
};
#pragma pack(pop)

// Threads the output pointer through the link collector 0x005d1e10 of each of the four member objects at
// +0xd0..+0xdc that are set, in order (each call receives the pointer the previous one returned); returns the
// final pointer (the argument itself when no member is set). `ret 4`.
// FUNCTION: GP4 0x005ce2f0
uint32_t* __fastcall FUN_005ce2f0(Unknown_005ce2f0* self, void* /*edx*/, uint32_t* out) {
    for (int i = 0; i < 4; i++) {
        if (self->Members[i] != nullptr) {
            out = gp4::thiscall_<0x005d1e10, uint32_t*>(self->Members[i], out);
        }
    }
    return out;
}
GP4_IMPL(0x005ce2f0, FUN_005ce2f0, "thiscall(ptr[0x100]:{0xd0*4/4:nptr[0x20]:{0xc:nptr[0x80]:{0x8:nptr[0x80]:{0x8:u32{=0}, 0x10:u32{0xe,0xf,0x10,0x13,0x14,0x1d,0x1e}, 0x18:u32{=0,0x1234}, 0x50:u32{=0,0x2345}, 0x64:u32{=0,0x3456}, 0x74:u32{=0,0x4567}}, 0x10:u32{0xe,0xf,0x10,0x13,0x14,0x1d,0x1e}, 0x18:u32{=0,0x1234}, 0x50:u32{=0,0x2345}, 0x64:u32{=0,0x3456}, 0x74:u32{=0,0x4567}}}}, ptr[0x200]:bytes) -> u32")
