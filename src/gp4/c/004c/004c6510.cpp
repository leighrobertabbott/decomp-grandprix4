#include <gp4/gp4.h>

// Runs the element constructor 0x0048ec00 over six 0x10-byte elements in each of ten 0x144-byte blocks starting
// at 0x00a70a40 (through the array helper 0x00446870).
// FUNCTION: GP4 0x004c6510
void __cdecl FUN_004c6510() {
    uint8_t* block = &GP4_GLOBAL(uint8_t, 0x00a70a40);
    for (int32_t i = 10; i != 0; i--) {
        gp4::stdcall_<0x00446870, void>(block, 0x10, 6, 0x0048ec00);
        block += 0x144;
    }
}
GP4_IMPL(0x004c6510, FUN_004c6510, "cdecl() -> void")
