#include <gp4/gp4.h>

// Tail jump to the empty routine 0x004845c0 (a single `ret`): `jmp 0x4845c0`.
// FUNCTION: GP4 0x004845b0
void __cdecl FUN_004845b0() { gp4::cdecl_<0x004845c0, void>(); }
GP4_IMPL(0x004845b0, FUN_004845b0, "cdecl() -> void")
