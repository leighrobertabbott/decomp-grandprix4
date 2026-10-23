#include <gp4/gp4.h>

// Static-object initialiser: runs the constructor thunk 0x005c29f0, then registers the
// destructor 0x005c2a10 with the CRT's atexit (0x005daa79) and returns its result.
// FUNCTION: GP4 0x005c29e0
int __cdecl FUN_005c29e0() {
    gp4::cdecl_<0x005c29f0, int>();
    return gp4::cdecl_<0x005daa79, int>(0x005c2a10);
}
GP4_IMPL(0x005c29e0, FUN_005c29e0, "cdecl() -> i32")
