#include <gp4/gp4.h>
#include <gp4/d3d8.h>

// Clears the depth buffer (flags 3 = target|zbuffer) to z = 1.0 and the colour to 0xff000000 on the
// global device, returning the device's HRESULT.
// FUNCTION: GP4 0x005b5290
int32_t __cdecl FUN_005b5290() {
    return GP4_D3D_DEVICE->Clear(0, nullptr, 3, 0xff000000, 1.0f, 0);
}
GP4_IMPL(0x005b5290, FUN_005b5290, "cdecl() -> i32; globals=layout=d3ddev_00b2e808")
