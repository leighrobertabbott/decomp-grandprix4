#include <gp4/gp4.h>
#include <gp4/d3d8.h>

// End of a rendered frame on the global device: EndScene, the message pump 0x005086b0, then
// TestCooperativeLevel. When the device is usable (HRESULT >= 0) the frame is presented
// (Present(NULL, NULL, NULL, NULL)); when it reports D3DERR_DEVICENOTRESET (0x88760868) the flag byte
// 0x00b2dcf8 is set so the caller resets the device.
// FUNCTION: GP4 0x005b51d0
void __cdecl FUN_005b51d0() {
    GP4_D3D_DEVICE->EndScene();
    gp4::cdecl_<0x005086b0, int32_t>();
    const int32_t result = GP4_D3D_DEVICE->TestCooperativeLevel();
    if (result >= 0) {
        GP4_D3D_DEVICE->Present(nullptr, nullptr, nullptr, nullptr);
        return;
    }
    if (result == (int32_t)0x88760868) {
        GP4_GLOBAL(uint8_t, 0x00b2dcf8) = 1;
    }
}
GP4_IMPL(0x005b51d0, FUN_005b51d0, "cdecl() -> void; globals=layout=d3ddev_00b2e808; emu=skip:win32 PeekMessageA")
