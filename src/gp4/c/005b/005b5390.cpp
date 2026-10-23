#include <gp4/gp4.h>

// atexit destructor of the static pool at 0x00b475c8: runs the shared pool-teardown routine
// 0x005b9de0 on it (`mov ecx, 0xb475c8; jmp 0x5b9de0`), which frees the block list.
// FUNCTION: GP4 0x005b5390
void __cdecl FUN_005b5390() {
    gp4::thiscall_<0x005b9de0, void>((void*)0x00b475c8);
}
GP4_IMPL(0x005b5390, FUN_005b5390, "cdecl() -> void")
