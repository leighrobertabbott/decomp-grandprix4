#include <gp4/gp4.h>
#include <gp4/d3d8.h>

#pragma pack(push, 1)
struct Unknown_0044cad0 {
    uint8_t Unknown00[8];
    IDirect3DDevice8* Device08;
    uint8_t Unknown0c[0x10];
    D3DVIEWPORT8 Viewport1c;
};
#pragma pack(pop)

// Stores the viewport (6 dwords) at +0x1c of the object and applies it to the device held at +8
// (device vtable +0xa0 = SetViewport, called with the caller's viewport pointer); returns its HRESULT.
// FUNCTION: GP4 0x0044cad0
int32_t __fastcall FUN_0044cad0(Unknown_0044cad0* self, void* /*edx*/, const D3DVIEWPORT8* viewport) {
    self->Viewport1c = *viewport;
    return self->Device08->SetViewport(viewport);
}
GP4_IMPL(0x0044cad0, FUN_0044cad0, "thiscall(ptr[0x40]:{8:ptr[16]:com=IDirect3DDevice8}, ptr[0x20]:bytes) -> i32")
