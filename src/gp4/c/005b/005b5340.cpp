#include <gp4/gp4.h>

// Static-object initialiser: runs the constructor thunk 0x005b5350, then registers the
// destructor 0x005b5370 with the CRT's atexit (0x005daa79) and returns its result.
// FUNCTION: GP4 0x005b5340
int __cdecl FUN_005b5340() {
    gp4::cdecl_<0x005b5350, int>();
    return gp4::cdecl_<0x005daa79, int>(0x005b5370);
}
GP4_IMPL(0x005b5340, FUN_005b5340, "cdecl() -> i32")
