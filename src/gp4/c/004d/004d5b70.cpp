#include <gp4/gp4.h>

// Copies a 16-byte GUID-like record from src to dst with the first dword and the next two words
// byte-swapped (big-endian <-> little-endian); the last 8 bytes are copied unchanged. Does nothing when
// either pointer is null.
// FUNCTION: GP4 0x004d5b70
void __stdcall FUN_004d5b70(const uint8_t* src, uint8_t* dst) {
    gp4::cdecl_<0x005ae990, void>();
    if (src != nullptr && dst != nullptr) {
        dst[3] = src[0];
        dst[2] = src[1];
        dst[1] = src[2];
        dst[0] = src[3];
        dst[5] = src[4];
        dst[4] = src[5];
        dst[7] = src[6];
        dst[6] = src[7];
        dst[8] = src[8];
        dst[9] = src[9];
        dst[10] = src[10];
        dst[11] = src[11];
        dst[12] = src[12];
        dst[13] = src[13];
        dst[14] = src[14];
        dst[15] = src[15];
    }
}
GP4_IMPL(0x004d5b70, FUN_004d5b70, "stdcall(nptr[16]:bytes, nptr[16]:bytes) -> void")
