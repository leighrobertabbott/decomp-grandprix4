#include <gp4/gp4.h>

// Static-object initialiser: runs the constructor thunk 0x005b5410, then registers the
// destructor 0x005b5430 with the CRT's atexit (0x005daa79) and returns its result.
// FUNCTION: GP4 0x005b5400
int __cdecl FUN_005b5400() {
    gp4::cdecl_<0x005b5410, int>();
    return gp4::cdecl_<0x005daa79, int>(0x005b5430);
}
GP4_IMPL(0x005b5400, FUN_005b5400, "cdecl() -> i32")
