#include <gp4/gp4.h>

// atexit destructor of the static pool at 0x00b2dd28: runs the shared pool-teardown routine
// 0x005b8a50 on it (`mov ecx, 0xb2dd28; jmp 0x5b8a50`), which frees the block list.
// FUNCTION: GP4 0x005b4fe0
void __cdecl FUN_005b4fe0() {
    gp4::thiscall_<0x005b8a50, void>((void*)0x00b2dd28);
}
GP4_IMPL(0x005b4fe0, FUN_005b4fe0, "cdecl() -> void")
