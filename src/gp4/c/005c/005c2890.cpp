#include <gp4/gp4.h>

// Reads from the in-memory stream `handle` (tables at 0x00b47670 current pointer, 0x00b476b0 limit,
// 0x00b476d0 position, 0x00b476f3 end-of-stream flag byte, 0x00b4771b closed flag byte): copies
// size*count bytes to `dst`, clipped to the bytes left before the limit (setting the end flag when
// the limit is reached), advances the pointer and position, and returns the number of bytes copied
// (0 for a closed stream).
// FUNCTION: GP4 0x005c2890
uint32_t __cdecl FUN_005c2890(uint32_t* dst, int32_t size, int32_t count, int32_t handle) {
    if (GP4_ARRAY(uint8_t, 0x00b4771b)[handle] != 0) {
        return 0;
    }
    uint32_t n = (uint32_t)(size * count);
    const int32_t position = GP4_ARRAY(int32_t, 0x00b476d0)[handle];
    if ((int32_t)(position + n) >= GP4_ARRAY(int32_t, 0x00b476b0)[handle]) {
        n = (uint32_t)(GP4_ARRAY(int32_t, 0x00b476b0)[handle] - position);
        GP4_ARRAY(uint8_t, 0x00b476f3)[handle] = 1;
    }
    const uint32_t* src = GP4_ARRAY(const uint32_t*, 0x00b47670)[handle];
    for (uint32_t words = n >> 2; words != 0; words--) {
        *dst++ = *src++;
    }
    const uint8_t* srcBytes = (const uint8_t*)src;
    uint8_t* dstBytes = (uint8_t*)dst;
    for (uint32_t rest = n & 3; rest != 0; rest--) {
        *dstBytes++ = *srcBytes++;
    }
    GP4_ARRAY(uint8_t*, 0x00b47670)[handle] = GP4_ARRAY(uint8_t*, 0x00b47670)[handle] + n;
    GP4_ARRAY(int32_t, 0x00b476d0)[handle] = GP4_ARRAY(int32_t, 0x00b476d0)[handle] + n;
    return n;
}
GP4_IMPL(0x005c2890, FUN_005c2890, "cdecl(ptr[0x120]:bytes, i32[0..8], i32[0..8], i32[0..7]) -> u32; gfields={0x00b47670*32/4:ptr[0x100]:bytes, 0x00b476b0*32/4:i32{=4,5,8,16,40}, 0x00b476d0*32/4:i32{=0,1,2,3}, 0x00b4771b*8/1:u8{=0,0,1}}")
