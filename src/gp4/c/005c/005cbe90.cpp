#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005cbe90 {
    uint8_t Unknown00[0x118];
};
#pragma pack(pop)

// Calls 0x005cc220 on the object repeatedly until it reports (nonzero) that its use counter ran out.
// FUNCTION: GP4 0x005cbe90
void __fastcall FUN_005cbe90(Unknown_005cbe90* self, void* /*edx*/) {
    uint8_t done;
    do {
        done = gp4::thiscall_<0x005cc220, uint8_t>(self);
    } while (done == 0);
}
GP4_IMPL(0x005cbe90, FUN_005cbe90,
         "thiscall(ptr[0x118]:{0:nptr[16]:com=IDirect3DTexture8, 0x10c:i32{=0,1,2,3,-1}, 0x114:u32[0..63]}) -> void; globals=layout=d3ddev_00b2e808")
