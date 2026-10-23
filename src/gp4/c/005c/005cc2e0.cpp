#include <gp4/gp4.h>
#include <gp4/d3d8.h>

typedef void(__stdcall* OutputDebugStringA_t)(const char* text);

#pragma pack(push, 1)
struct Unknown_005cc2e0 {
    uint8_t Unknown00[0x2148c];
    IDirect3DTexture8* Texture2148c;
};
#pragma pack(pop)

// Unbinds texture stages 0 and 1 on the Direct3D device, then releases the font texture held at
// +0x2148c (logging the "Font_Released!" banner first) and clears the pointer.
// FUNCTION: GP4 0x005cc2e0
void __fastcall FUN_005cc2e0(Unknown_005cc2e0* self) {
    GP4_D3D_DEVICE->SetTexture(0, nullptr);
    GP4_D3D_DEVICE->SetTexture(1, nullptr);
    if (self->Texture2148c != nullptr) {
        GP4_IAT(OutputDebugStringA_t, 0x005f0290)(GP4_ARRAY(const char, 0x009ed930));
        self->Texture2148c->Release();
        self->Texture2148c = nullptr;
    }
}
GP4_IMPL(0x005cc2e0, FUN_005cc2e0, "thiscall(ptr[0x21500]:{0x2148c:nptr[16]:com=IDirect3DTexture8}) -> void; globals=layout=d3ddev_00b2e808")
