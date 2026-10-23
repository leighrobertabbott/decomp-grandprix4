#include <gp4/gp4.h>
#include <gp4/d3d8.h>

typedef void(__stdcall* OutputDebugStringA_t)(const char* text);

// Releases the Direct3D8 object g_pD3D at 0x00a6c100 (vtable +8). A non-zero reference count left
// after the first release is logged with the "ref count non 0" message through sprintf
// (0x005db088) and OutputDebugStringA, and the object is released until the count reaches zero;
// otherwise "D3D_DestroyD3DObject() ok" is logged. The global is cleared in both cases; a null
// global does nothing.
// FUNCTION: GP4 0x005052e0
void __cdecl D3D_DestroyD3DObject() {
    IDirect3D8* d3d = GP4_GLOBAL(IDirect3D8*, 0x00a6c100);
    if (d3d == nullptr) {
        return;
    }
    uint32_t refs = d3d->Release();
    if (refs != 0) {
        char message[0xc8];
        gp4::cdecl_<0x005db088, int>(message, GP4_ARRAY(const char, 0x0066c1a8), refs);
        GP4_IAT(OutputDebugStringA_t, 0x005f0290)(message);
        do {
            refs = GP4_GLOBAL(IDirect3D8*, 0x00a6c100)->Release();
        } while (refs != 0);
        GP4_GLOBAL(IDirect3D8*, 0x00a6c100) = nullptr;
        return;
    }
    GP4_IAT(OutputDebugStringA_t, 0x005f0290)(GP4_ARRAY(const char, 0x0066c18c));
    GP4_GLOBAL(IDirect3D8*, 0x00a6c100) = nullptr;
}
GP4_IMPL(0x005052e0, D3D_DestroyD3DObject, "cdecl() -> void; gfields={0x00a6c100:nptr[16]:com=IDirect3D8}")
