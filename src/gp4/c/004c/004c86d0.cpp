#include <gp4/gp4.h>
#include <gp4/d3d8.h>

#pragma pack(push, 1)
struct Renderer_004c86d0 {
    uint8_t Unknown00[8];
    IDirect3DDevice8* Device08;
    uint8_t Unknown0c[0x534 - 0xc];
    uint32_t LightEnabled534;
    uint8_t Unknown538[0x20d8 - 0x538];
    uint8_t LightValid20d8;
    uint8_t Unknown20d9[7];
    uint32_t Light20e0[26];
};

struct Unknown_004c86d0 {
    uint8_t Unknown00[4];
    Renderer_004c86d0* Renderer04;
    uint8_t Unknown08[0x40];
    int32_t Value48;
    uint8_t Unknown4c[0x1c];
    uint32_t Light68[26];  // a D3DLIGHT8
};
#pragma pack(pop)

// Pushes the object's light (the D3DLIGHT8 at +0x68) to the renderer's device as light 0 (SetLight), keeping a
// copy in the renderer when that succeeds, records slot 0x8b with the dword at +0x48, switches light 0 on or
// off (LightEnable, low byte of the argument), remembers the state in the renderer when that succeeds and
// records slot 0x89 with it, both through FUN_0044d290.
// FUNCTION: GP4 0x004c86d0
void __fastcall FUN_004c86d0(Unknown_004c86d0* self, void* /*edx*/, uint32_t enable) {
    Renderer_004c86d0* renderer = self->Renderer04;
    if (renderer->Device08->SetLight(0, reinterpret_cast<const D3DLIGHT8*>(self->Light68)) >= 0) {
        renderer->LightValid20d8 = 1;
        for (int i = 0; i < 26; i++) {
            renderer->Light20e0[i] = self->Light68[i];
        }
    }
    gp4::thiscall_<0x0044d290, int32_t>(self->Renderer04, 0x8b, self->Value48);
    renderer = self->Renderer04;
    uint32_t state = enable & 0xffu;
    if (renderer->Device08->LightEnable(0, static_cast<int32_t>(state)) >= 0) {
        renderer->LightEnabled534 = state;
    }
    gp4::thiscall_<0x0044d290, int32_t>(self->Renderer04, 0x89, state);
}
GP4_IMPL(0x004c86d0, FUN_004c86d0,
         "thiscall(ptr[0x100]:{*bytes, 4:ptr[0x2200]:{*bytes, 8:ptr[16]:com=IDirect3DDevice8}}, u32{=0,1,2,0x101,0xffffff01}) -> void")
