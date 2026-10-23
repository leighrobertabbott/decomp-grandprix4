#include <gp4/gp4.h>
#include <gp4/x87.h>

// Classifies the point held in the dwords 0x00a69878 / 0x00a69880 / 0x00a6987c (x / y / z, scaled
// by [0x005f0aa4]; y raised by [0x005f04d8]) through the collision-mesh point query 0x00453330 (no
// out pointer: the surface code of the enclosing triangle, -1 on a miss, taken as 3), and
// overwrites 0x00a69878 with the mapped class: 2 -> 0, 4 -> 1, 8 -> 3, 0x10 -> 4, 0x20 -> 5; any
// other code -> 3, that code also being stored in 0x00a564d4.
// FUNCTION: GP4 0x0049eeb0
void __cdecl FUN_0049eeb0() {
    using namespace gp4::x87;
    const float x = narrow_f32(ext_i32(GP4_GLOBAL(int32_t, 0x00a69878)) * ext_f32(GP4_GLOBAL(float, 0x005f0aa4)));
    const float z = narrow_f32(ext_i32(GP4_GLOBAL(int32_t, 0x00a6987c)) * ext_f32(GP4_GLOBAL(float, 0x005f0aa4)));
    const float y = narrow_f32(ext_i32(GP4_GLOBAL(int32_t, 0x00a69880)) * ext_f32(GP4_GLOBAL(float, 0x005f0aa4)) +
                               ext_f32(GP4_GLOBAL(float, 0x005f04d8)));
    int code = gp4::cdecl_<0x00453330, int>(x, y, z, static_cast<float*>(nullptr));
    if (code == -1)
        code = 3;
    switch (code) {
    case 2:
        GP4_GLOBAL(int32_t, 0x00a69878) = 0;
        return;
    case 4:
        GP4_GLOBAL(int32_t, 0x00a69878) = 1;
        return;
    case 8:
        break;
    case 0x10:
        GP4_GLOBAL(int32_t, 0x00a69878) = 4;
        return;
    case 0x20:
        GP4_GLOBAL(int32_t, 0x00a69878) = 5;
        return;
    default:
        GP4_GLOBAL(int32_t, 0x00a564d4) = code;
        break;
    }
    GP4_GLOBAL(int32_t, 0x00a69878) = 3;
}
GP4_IMPL(0x0049eeb0, FUN_0049eeb0, "cdecl() -> void; globals=layout=mesh_00453330; gfields={0x00a69878:i32, 0x00a6987c:i32, 0x00a69880:i32}")
