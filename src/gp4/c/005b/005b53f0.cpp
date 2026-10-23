#include <gp4/gp4.h>

// atexit destructor of the static pool at 0x00b308d8: runs the shared pool-teardown routine
// 0x005bada0 on it (`mov ecx, 0xb308d8; jmp 0x5bada0`), which frees the block list.
// FUNCTION: GP4 0x005b53f0
void __cdecl FUN_005b53f0() {
    gp4::thiscall_<0x005bada0, void>((void*)0x00b308d8);
}
GP4_IMPL(0x005b53f0, FUN_005b53f0, "cdecl() -> void")
