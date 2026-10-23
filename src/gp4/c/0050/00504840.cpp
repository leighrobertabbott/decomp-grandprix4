#include <gp4/gp4.h>
#include <gp4/d3d8.h>

// Picks the first depth/stencil format that satisfies the requested depth bits (0x00ae672c) and
// stencil bits (0x00ae667c) and that the adapter supports as a depth-stencil surface matching the
// render-target format: D16, D15S1, D24X8, D24S8, D24X4S4, D32 in that order. Writes it to *out and
// returns 1; returns 0 when none fits.
static inline bool TryDepthFormat(uint32_t adapter, uint32_t deviceType, uint32_t adapterFormat,
                                  uint32_t depthFormat) {
    if (GP4_GLOBAL(IDirect3D8*, 0x00a6c100)->CheckDeviceFormat(adapter, deviceType, adapterFormat,
                                                               2 /*D3DUSAGE_DEPTHSTENCIL*/,
                                                               1 /*D3DRTYPE_SURFACE*/,
                                                               depthFormat) < 0) {
        return false;
    }
    if (GP4_GLOBAL(IDirect3D8*, 0x00a6c100)->CheckDepthStencilMatch(adapter, deviceType, adapterFormat,
                                                                    adapterFormat, depthFormat) < 0) {
        return false;
    }
    return true;
}

// FUNCTION: GP4 0x00504840
int __cdecl FUN_00504840(uint32_t adapter, uint32_t deviceType, uint32_t adapterFormat,
                         uint32_t* out) {
    uint32_t depth = GP4_GLOBAL(uint32_t, 0x00ae672c);
    uint32_t stencil = GP4_GLOBAL(uint32_t, 0x00ae667c);
    if (depth <= 16 && stencil == 0 && TryDepthFormat(adapter, deviceType, adapterFormat, 0x50)) {
        *out = 0x50;  // D3DFMT_D16
        return 1;
    }
    depth = GP4_GLOBAL(uint32_t, 0x00ae672c);
    stencil = GP4_GLOBAL(uint32_t, 0x00ae667c);
    if (depth <= 15 && stencil <= 1 && TryDepthFormat(adapter, deviceType, adapterFormat, 0x49)) {
        *out = 0x49;  // D3DFMT_D15S1
        return 1;
    }
    depth = GP4_GLOBAL(uint32_t, 0x00ae672c);
    stencil = GP4_GLOBAL(uint32_t, 0x00ae667c);
    if (depth <= 24 && stencil == 0 && TryDepthFormat(adapter, deviceType, adapterFormat, 0x4d)) {
        *out = 0x4d;  // D3DFMT_D24X8
        return 1;
    }
    depth = GP4_GLOBAL(uint32_t, 0x00ae672c);
    stencil = GP4_GLOBAL(uint32_t, 0x00ae667c);
    if (depth <= 24 && stencil <= 8 && TryDepthFormat(adapter, deviceType, adapterFormat, 0x4b)) {
        *out = 0x4b;  // D3DFMT_D24S8
        return 1;
    }
    depth = GP4_GLOBAL(uint32_t, 0x00ae672c);
    stencil = GP4_GLOBAL(uint32_t, 0x00ae667c);
    if (depth <= 24 && stencil <= 4 && TryDepthFormat(adapter, deviceType, adapterFormat, 0x4f)) {
        *out = 0x4f;  // D3DFMT_D24X4S4
        return 1;
    }
    depth = GP4_GLOBAL(uint32_t, 0x00ae672c);
    stencil = GP4_GLOBAL(uint32_t, 0x00ae667c);
    if (depth <= 32 && stencil == 0 && TryDepthFormat(adapter, deviceType, adapterFormat, 0x47)) {
        *out = 0x47;  // D3DFMT_D32
        return 1;
    }
    return 0;
}
GP4_IMPL(0x00504840, FUN_00504840, "cdecl(u32[0..3], u32{=1,2,3}, u32{=0x14,0x15,0x16,0x17,0x18,0x19}, ptr[8]) -> i32; gfields={0x00a6c100:ptr[16]:com=IDirect3D8, 0x00ae672c:u32{=0,15,16,17,24,25,32,33}, 0x00ae667c:u32{=0,1,2,4,5,8,9}}")
