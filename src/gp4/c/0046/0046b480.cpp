#include <gp4/gp4.h>

// Tail jump to the empty routine 0x0046b840 (a single `ret`): `jmp 0x46b840`.
// FUNCTION: GP4 0x0046b480
void __cdecl FUN_0046b480() { gp4::cdecl_<0x0046b840, void>(); }
GP4_IMPL(0x0046b480, FUN_0046b480, "cdecl() -> void")
