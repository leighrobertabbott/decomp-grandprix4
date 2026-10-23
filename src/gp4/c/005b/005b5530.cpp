#include <gp4/gp4.h>

// atexit destructor of the static pool at 0x00b348e8: runs the shared pool-teardown routine
// 0x005d9290 on it (`mov ecx, 0xb348e8; jmp 0x5d9290`), which frees the block list.
// FUNCTION: GP4 0x005b5530
void __cdecl FUN_005b5530() {
    gp4::thiscall_<0x005d9290, void>((void*)0x00b348e8);
}
GP4_IMPL(0x005b5530, FUN_005b5530, "cdecl() -> void")
