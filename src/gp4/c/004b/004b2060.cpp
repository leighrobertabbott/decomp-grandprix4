#include <gp4/gp4.h>
#include <gp4/d3d8.h>

// Caches the value last set for texture stage 1, state 2 (D3DTSS_COLORARG1): when `value` differs from the
// cached dword at 0x0064c288, sets it on the device at 0x00a6c0fc and updates the cache.
// FUNCTION: GP4 0x004b2060
void __cdecl FUN_004b2060(int32_t value) {
    if (value != GP4_GLOBAL(int32_t, 0x0064c288)) {
        GP4_GLOBAL(IDirect3DDevice8*, 0x00a6c0fc)->SetTextureStageState(1, 2, value);
        GP4_GLOBAL(int32_t, 0x0064c288) = value;
    }
}
GP4_IMPL(0x004b2060, FUN_004b2060, "cdecl(i32{=0,1,2,3}) -> void; globals=fuzz:i32+layout=d3ddev_00a6c0fc; gfields={0x0064c288:i32{=0,1,2,3}}")
