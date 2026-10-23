#include <gp4/gp4.h>

// atexit destructor of the static pool at 0x00b348e8: runs the shared pool-teardown routine
// 0x005bb9b0 on it (`mov ecx, 0xb348e8; jmp 0x5bb9b0`), which frees the block list.
// FUNCTION: GP4 0x005b5510
void __cdecl FUN_005b5510() {
    gp4::thiscall_<0x005bb9b0, void>((void*)0x00b348e8);
}
GP4_IMPL(0x005b5510, FUN_005b5510, "cdecl() -> void")
