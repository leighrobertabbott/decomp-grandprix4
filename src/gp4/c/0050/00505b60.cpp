#include <gp4/gp4.h>
#include <gp4/d3d8.h>

typedef void(__stdcall* OutputDebugStringA_t)(const char* text);
typedef int(__stdcall* GetClientRect_t)(void* window, void* rect);

// Fetches the device's back buffer into 0x00a6e204 and its description into 0x00a6c528 (each failure is
// reported through OutputDebugStringA), stores the window's client rectangle twice (0x00ae669c, 0x00a6e208)
// and returns 0 when GetBackBuffer returned 0, otherwise logs "D3D_InitialiseBackBuffer() - ok" and returns 1.
// FUNCTION: GP4 0x00505b60
int32_t __cdecl FUN_00505b60() {
    IDirect3DDevice8* device = GP4_GLOBAL(IDirect3DDevice8*, 0x00a6c0fc);
    const int32_t backBuffer = device->GetBackBuffer(0, 0, &GP4_GLOBAL(IDirect3DSurface8*, 0x00a6e204));
    if (backBuffer < 0) {
        GP4_IAT(OutputDebugStringA_t, 0x005f0290)(GP4_ARRAY(const char, 0x0066c934));
    }
    IDirect3DSurface8* surface = GP4_GLOBAL(IDirect3DSurface8*, 0x00a6e204);
    if (surface->GetDesc(GP4_ARRAY(D3DSURFACE_DESC, 0x00a6c528)) < 0) {
        GP4_IAT(OutputDebugStringA_t, 0x005f0290)(GP4_ARRAY(const char, 0x0066c8f0));
    }
    GP4_IAT(GetClientRect_t, 0x005f02e8)(GP4_GLOBAL(void*, 0x00b1c7f0), GP4_ARRAY(void, 0x00ae669c));
    GP4_IAT(GetClientRect_t, 0x005f02e8)(GP4_GLOBAL(void*, 0x00b1c7f0), GP4_ARRAY(void, 0x00a6e208));
    if (backBuffer == 0) {
        return 0;
    }
    GP4_IAT(OutputDebugStringA_t, 0x005f0290)(GP4_ARRAY(const char, 0x0066c8d0));
    return 1;
}
GP4_IMPL(0x00505b60, FUN_00505b60, "cdecl() -> i32; gfields={0x00a6c0fc:ptr[16]:com=IDirect3DDevice8, 0x00a6e204:ptr[16]:com=IDirect3DSurface8}; emu=skip:win32 GetClientRect; comfail=off")
