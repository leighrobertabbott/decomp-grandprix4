#include <gp4/gp4.h>

// Calls the two-argument routine 0x0054c21d (stdcall, `ret 8`) with the constants 0xb48 and 200 and
// returns its result.
// FUNCTION: GP4 0x0054c1fd
int __cdecl FUN_0054c1fd() {
    return gp4::stdcall_<0x0054c21d, int>(0xb48, 200);
}
GP4_IMPL(0x0054c1fd, FUN_0054c1fd, "cdecl() -> i32; globals=fuzz:i32")
