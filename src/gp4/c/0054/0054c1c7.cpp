#include <gp4/gp4.h>

// Calls the two-argument routine 0x0054c21d (stdcall, `ret 8`) with the constants 0x895 and 200 and
// returns its result; esi, edi and ebp are saved around the call.
// FUNCTION: GP4 0x0054c1c7
int __cdecl FUN_0054c1c7() {
    return gp4::stdcall_<0x0054c21d, int>(0x895, 200);
}
GP4_IMPL(0x0054c1c7, FUN_0054c1c7, "cdecl() -> i32; globals=fuzz:i32")
