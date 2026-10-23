#include <gp4/gp4.h>

// Reads four bytes from `file` through 0x004d4790 and returns them as a big-endian dword.
// FUNCTION: GP4 0x005ac5d0
uint32_t __cdecl FUN_005ac5d0(void* file) {
    uint8_t b[4];
    gp4::cdecl_<0x004d4790, uint32_t>(reinterpret_cast<uint32_t>(file), reinterpret_cast<uint32_t>(b), 4u);
    uint32_t v = b[0];
    v = (v << 8) + b[1];
    v = (v << 8) + b[2];
    v = (v << 8) + b[3];
    return v;
}
GP4_IMPL(0x005ac5d0, FUN_005ac5d0, "cdecl(ptr[0x80]:{0:ptr[0x40]:bytes, 4:i32[4..0x30], 0xc:u32{=8,0x100,0x108,0x10c}}) -> u32")
