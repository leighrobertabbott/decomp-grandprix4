#include <gp4/gp4.h>

// Calls the two-argument routine 0x0054c21d (stdcall, `ret 8`) with the constants 0x897 and 200 and
// returns its result.
// FUNCTION: GP4 0x0054c20d
int __cdecl FUN_0054c20d() {
    return gp4::stdcall_<0x0054c21d, int>(0x897, 200);
}
GP4_IMPL(0x0054c20d, FUN_0054c20d, "cdecl() -> i32; globals=fuzz:i32")
