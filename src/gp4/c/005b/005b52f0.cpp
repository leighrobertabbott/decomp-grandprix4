#include <gp4/gp4.h>

// atexit destructor of the static pool at 0x00b36ac0: runs the shared pool-teardown routine
// 0x005b8cb0 on it (`mov ecx, 0xb36ac0; jmp 0x5b8cb0`), which frees the block list.
// FUNCTION: GP4 0x005b52f0
void __cdecl FUN_005b52f0() {
    gp4::thiscall_<0x005b8cb0, void>((void*)0x00b36ac0);
}
GP4_IMPL(0x005b52f0, FUN_005b52f0, "cdecl() -> void")
