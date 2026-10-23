#include <gp4/gp4.h>

// Tail jump to the empty routine 0x005b4700 (a single `ret`): `jmp 0x5b4700`.
// FUNCTION: GP4 0x004fe2e0
void __cdecl FUN_004fe2e0() { gp4::cdecl_<0x005b4700, void>(); }
GP4_IMPL(0x004fe2e0, FUN_004fe2e0, "cdecl() -> void")
