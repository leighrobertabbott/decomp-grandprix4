#include <gp4/gp4.h>
#include <gp4/d3d8.h>

#pragma pack(push, 1)
struct Unknown_0044cb20 { uint8_t Unknown00[8]; IDirect3DDevice8* Device08; uint8_t Unknown0c[0xf4]; };
#pragma pack(pop)

// Forwards its six stack arguments to IDirect3DDevice8::Clear (vtable +0x90) of the device held at +8 and returns the
// HRESULT.
// FUNCTION: GP4 0x0044cb20
int32_t __fastcall FUN_0044cb20(Unknown_0044cb20* self, void* /*edx*/, uint32_t count, const D3DRECT* rects,
                                uint32_t flags, uint32_t color, float z, uint32_t stencil) {
    return self->Device08->Clear(count, rects, flags, color, z, stencil);
}
GP4_IMPL(0x0044cb20, FUN_0044cb20, "thiscall(ptr[0x100]:{8:ptr[0x10]:com=IDirect3DDevice8}, i32[0..2], nptr[0x40]:bytes, u32, u32, f32, u32) -> i32")
