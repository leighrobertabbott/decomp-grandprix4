#include <gp4/gp4.h>

// Saves f1system.txt (0x0054c39b) when the two state bytes [0x008339ac] and [0x008339ad] differ. The callers
// overwrite eax (and ignore the flags) right after the call.
// FUNCTION: GP4 0x0054c388
void __cdecl FUN_0054c388() {
    if (GP4_GLOBAL(uint8_t, 0x008339ac) != GP4_GLOBAL(uint8_t, 0x008339ad)) {
        gp4::cdecl_<0x0054c39b, int>();
    }
}
GP4_IMPL(0x0054c388, FUN_0054c388, "cdecl() -> void; gfields={0x008339ac:u8{=0,1,2}, 0x008339ad:u8{=0,1,2}}")
