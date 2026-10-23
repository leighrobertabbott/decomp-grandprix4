#include <gp4/gp4.h>

// Reads 2 bytes from the stream `file` through 0x004d4790 and returns them as a big-endian 16-bit value:
// (first byte << 8) + second byte.
// FUNCTION: GP4 0x005ac620
int32_t __cdecl FUN_005ac620(uint32_t file) {
    uint8_t bytes[2];
    gp4::cdecl_<0x004d4790, uint32_t>(file, reinterpret_cast<uint32_t>(bytes), 2u);
    return (bytes[0] << 8) + bytes[1];
}
GP4_IMPL(0x005ac620, FUN_005ac620, "cdecl(u32) -> i32")
