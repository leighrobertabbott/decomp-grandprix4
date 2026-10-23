#include <gp4/gp4.h>

// After the empty routine 0x005ae990, forwards its single argument to 0x0046b280 (stdcall) and returns
// that routine's result.
// FUNCTION: GP4 0x004d4710
int __cdecl FUN_004d4710(void* arg) {
    gp4::cdecl_<0x005ae990, void>();
    return gp4::stdcall_<0x0046b280, int>(arg);
}
GP4_IMPL(0x004d4710, FUN_004d4710, "cdecl(ptr[0x40]:bytes) -> i32")
