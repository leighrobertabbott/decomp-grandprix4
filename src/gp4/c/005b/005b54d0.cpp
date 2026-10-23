#include <gp4/gp4.h>

// atexit destructor of the static pool at 0x00b2ee40: runs the shared pool-teardown routine
// 0x005bb440 on it (`mov ecx, 0xb2ee40; jmp 0x5bb440`), which frees the block list.
// FUNCTION: GP4 0x005b54d0
void __cdecl FUN_005b54d0() {
    gp4::thiscall_<0x005bb440, void>((void*)0x00b2ee40);
}
GP4_IMPL(0x005b54d0, FUN_005b54d0, "cdecl() -> void")
