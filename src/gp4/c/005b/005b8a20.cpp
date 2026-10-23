#include <gp4/gp4.h>
#include <gp4/d3d8.h>

// Sets texture stage state 0x18 to 0 on stages 0 and 1 of the Direct3D device.
// FUNCTION: GP4 0x005b8a20
void __cdecl FUN_005b8a20() {
    GP4_D3D_DEVICE->SetTextureStageState(0, 0x18, 0);
    GP4_D3D_DEVICE->SetTextureStageState(1, 0x18, 0);
}
GP4_IMPL(0x005b8a20, FUN_005b8a20, "cdecl() -> void; globals=layout=d3ddev_00b2e808")
