#include <gp4/gp4.h>

// A single `ret`: every register and flag is left as the caller set it
// (callers read eax afterwards, so this is a regs routine, not a void cdecl).
// FUNCTION: GP4 0x0054d708
void __cdecl FUN_0054d708(gp4::Regs*) {}
GP4_IMPL(0x0054d708, FUN_0054d708, "regs() -> ()")
