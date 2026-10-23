#include <gp4/gp4.h>

// Reads one byte from the stream `file` through 0x004d4790 into the low byte of the argument slot
// itself and returns it. Only al is meaningful (the upper bits of eax are leftover register content).
// FUNCTION: GP4 0x005ac690
uint8_t __cdecl FUN_005ac690(uint32_t file) {
    gp4::cdecl_<0x004d4790, uint32_t>(file, reinterpret_cast<uint32_t>(&file), 1u);
    return static_cast<uint8_t>(file);
}
GP4_IMPL(0x005ac690, FUN_005ac690, "cdecl(u32) -> u8")
