#include <gp4/gp4.h>

#pragma pack(push, 1)
struct Unknown_005bb0d0 {
    uint8_t Unknown00[0x20];
};
#pragma pack(pop)

// Pure forwarder: `jmp 0x005cce90` (thiscall, no stack arguments). 0x005cce90 is the Direct3D resource
// release of the object (unbinds texture stages 0 and 1 and stream 0 and releases the buffer at +0 when
// the flag at +0x1c is set); this entry just tail-calls it with the same ecx.
// FUNCTION: GP4 0x005bb0d0
void __fastcall FUN_005bb0d0(Unknown_005bb0d0* self, void* /*edx*/) {
    gp4::thiscall_<0x005cce90, void>(self);
}
GP4_IMPL(0x005bb0d0, FUN_005bb0d0, "thiscall(ptr[0x40]:{0:nptr[0x20]:com=IDirect3DVertexBuffer8, 0x1c:u8{=0,1,1}}) -> void; globals=layout=d3ddev_00b2e808")
