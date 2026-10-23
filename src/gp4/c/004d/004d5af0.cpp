#include <gp4/gp4.h>

// Runs the empty routine 0x005ae990, then (both pointers non-null) copies a 16-byte GUID-shaped record from
// `src` to `dst`, byte-swapping the first dword and the next two words (Data1 / Data2 / Data3 endianness
// flip) and copying the remaining eight bytes unchanged. `ret 8`.
// FUNCTION: GP4 0x004d5af0
void __stdcall FUN_004d5af0(uint8_t* dst, const uint8_t* src) {
    gp4::cdecl_<0x005ae990, void>();
    if (dst != nullptr && src != nullptr) {
        dst[0] = src[3];
        dst[1] = src[2];
        dst[2] = src[1];
        dst[3] = src[0];
        dst[4] = src[5];
        dst[5] = src[4];
        dst[6] = src[7];
        dst[7] = src[6];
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
GP4_IMPL(0x004d5af0, FUN_004d5af0, "stdcall(nptr[0x10]:bytes, nptr[0x10]:bytes) -> void")
