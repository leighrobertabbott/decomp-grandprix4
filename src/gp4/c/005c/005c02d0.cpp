#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005c02d0 {
    uint8_t Unknown00[0x40];
    uint8_t Member40[1];
};
#pragma pack(pop)

// Destructor body: releases the object's Direct3D resources through the thunk 0x005c26a0 (-> 0x005cd720),
// then runs the (empty) destructor 0x005ae990 on the member at +0x40 and on the object itself. (The SEH
// frame the compiler builds around the calls is not reproduced.)
// FUNCTION: GP4 0x005c02d0
void __fastcall FUN_005c02d0(Unknown_005c02d0* self, void* /*edx*/) {
    gp4::thiscall_<0x005c26a0, void>(self);
    gp4::thiscall_<0x005ae990, void>(self->Member40);
    gp4::thiscall_<0x005ae990, void>(self);
}
GP4_IMPL(0x005c02d0, FUN_005c02d0, "thiscall(ptr[0x48]:{0:nptr[0x20]:com=IDirect3DVertexBuffer8, 4:u32, 0x14:u32{=0,1,2}, 0x1c:nptr[0x20]:bytes}) -> void; globals=layout=d3ddev_00b2e808")
