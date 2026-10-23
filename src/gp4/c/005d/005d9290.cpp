#include <gp4/gp4.h>

// Tail jump to the empty routine 0x005ae990 (a single `ret`): `jmp 0x5ae990`.
// FUNCTION: GP4 0x005d9290
void __cdecl FUN_005d9290() { gp4::cdecl_<0x005ae990, void>(); }
GP4_IMPL(0x005d9290, FUN_005d9290, "cdecl() -> void")
