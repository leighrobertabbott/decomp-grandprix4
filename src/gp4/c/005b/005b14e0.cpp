#include <gp4/gp4.h>

// Reads a big-endian 32-bit value from four bytes.
// FUNCTION: GP4 0x005b14e0
uint32_t __stdcall FUN_005b14e0(const uint8_t* bytes) {
    return (((uint32_t)bytes[0] * 0x100 + (uint32_t)bytes[1]) * 0x100 + (uint32_t)bytes[2]) * 0x100 +
           (uint32_t)bytes[3];
}
GP4_IMPL(0x005b14e0, FUN_005b14e0, "stdcall(ptr[0x10]:bytes) -> u32")
