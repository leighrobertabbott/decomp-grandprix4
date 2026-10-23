#include <gp4/gp4.h>

// atexit destructor of the static pool at 0x00b2dcf0: runs the shared pool-teardown routine
// 0x005b5030 on it (`mov ecx, 0xb2dcf0; jmp 0x5b5030`), which frees the block list.
// FUNCTION: GP4 0x005b45d0
void __cdecl FUN_005b45d0() {
    gp4::thiscall_<0x005b5030, void>((void*)0x00b2dcf0);
}
GP4_IMPL(0x005b45d0, FUN_005b45d0, "cdecl() -> void")
