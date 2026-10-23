#include <gp4/gp4.h>
#include <gp4/d3d8.h>

// Caches the value last set for texture stage 0, state 4 (D3DTSS_COLORARG0): when `value` differs from the
// cached dword at 0x0064c270, sets it on the device at 0x00a6c0fc and updates the cache.
// FUNCTION: GP4 0x004b1f70
void __cdecl FUN_004b1f70(int32_t value) {
    if (value != GP4_GLOBAL(int32_t, 0x0064c270)) {
        GP4_GLOBAL(IDirect3DDevice8*, 0x00a6c0fc)->SetTextureStageState(0, 4, value);
        GP4_GLOBAL(int32_t, 0x0064c270) = value;
    }
}
GP4_IMPL(0x004b1f70, FUN_004b1f70, "cdecl(i32{=0,1,2,3}) -> void; globals=fuzz:i32+layout=d3ddev_00a6c0fc; gfields={0x0064c270:i32{=0,1,2,3}}")
