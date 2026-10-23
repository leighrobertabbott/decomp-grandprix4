#include <gp4/gp4.h>

// atexit destructor of the static pool at 0x00b47188: runs the shared pool-teardown routine
// 0x005baf70 on it (`mov ecx, 0xb47188; jmp 0x5baf70`), which frees the block list.
// FUNCTION: GP4 0x005b5430
void __cdecl FUN_005b5430() {
    gp4::thiscall_<0x005baf70, void>((void*)0x00b47188);
}
GP4_IMPL(0x005b5430, FUN_005b5430, "cdecl() -> void")
