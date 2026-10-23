#include <gp4/gp4.h>

// Tail jump to the empty routine 0x005019c0 (a single `ret`): `jmp 0x5019c0`.
// FUNCTION: GP4 0x005019b0
void __cdecl FUN_005019b0() { gp4::cdecl_<0x005019c0, void>(); }
GP4_IMPL(0x005019b0, FUN_005019b0, "cdecl() -> void")
