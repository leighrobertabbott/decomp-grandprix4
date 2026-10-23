#include <gp4/gp4.h>

// Tail jump to the empty routine 0x0046b8e0 (a single `ret`): `jmp 0x46b8e0`.
// FUNCTION: GP4 0x0046b490
void __cdecl FUN_0046b490() { gp4::cdecl_<0x0046b8e0, void>(); }
GP4_IMPL(0x0046b490, FUN_0046b490, "cdecl() -> void")
