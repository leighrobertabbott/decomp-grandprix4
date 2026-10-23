#include <gp4/gp4.h>

// atexit destructor of the static pool at 0x00b2dd20: runs the shared pool-teardown routine
// 0x005b8280 on it (`mov ecx, 0xb2dd20; jmp 0x5b8280`), which frees the block list.
// FUNCTION: GP4 0x005b4fa0
void __cdecl FUN_005b4fa0() {
    gp4::thiscall_<0x005b8280, void>((void*)0x00b2dd20);
}
GP4_IMPL(0x005b4fa0, FUN_005b4fa0, "cdecl() -> void")
