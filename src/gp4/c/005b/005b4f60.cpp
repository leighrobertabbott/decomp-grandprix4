#include <gp4/gp4.h>

// atexit destructor of the static pool at 0x00b2e5b0: runs the shared pool-teardown routine
// 0x005b7d80 on it (`mov ecx, 0xb2e5b0; jmp 0x5b7d80`), which frees the block list.
// FUNCTION: GP4 0x005b4f60
void __cdecl FUN_005b4f60() {
    gp4::thiscall_<0x005b7d80, void>((void*)0x00b2e5b0);
}
GP4_IMPL(0x005b4f60, FUN_005b4f60, "cdecl() -> void")
