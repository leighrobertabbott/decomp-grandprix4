#include <gp4/gp4.h>

// Writes the 4x4 float identity matrix (16 floats) to the buffer.
// FUNCTION: GP4 0x005b4f20
void __cdecl FUN_005b4f20(float* m) {
    for (int32_t i = 0; i < 16; i++) {
        m[i] = 0.0f;
    }
    m[0] = 1.0f;
    m[5] = 1.0f;
    m[10] = 1.0f;
    m[15] = 1.0f;
}
GP4_IMPL(0x005b4f20, FUN_005b4f20, "cdecl(ptr[0x48]:bytes) -> void")
