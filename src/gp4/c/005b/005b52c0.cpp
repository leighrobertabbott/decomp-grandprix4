#include <gp4/gp4.h>

// Static-object initialiser: runs the constructor thunk 0x005b52d0, then registers the
// destructor 0x005b52f0 with the CRT's atexit (0x005daa79) and returns its result.
// FUNCTION: GP4 0x005b52c0
int __cdecl FUN_005b52c0() {
    gp4::cdecl_<0x005b52d0, int>();
    return gp4::cdecl_<0x005daa79, int>(0x005b52f0);
}
GP4_IMPL(0x005b52c0, FUN_005b52c0, "cdecl() -> i32")
