#include <gp4/gp4.h>

// atexit destructor of the static pool at 0x00b2ec28: runs the shared pool-teardown routine
// 0x005b9650 on it (`mov ecx, 0xb2ec28; jmp 0x5b9650`), which frees the block list.
// FUNCTION: GP4 0x005b5370
void __cdecl FUN_005b5370() {
    gp4::thiscall_<0x005b9650, void>((void*)0x00b2ec28);
}
GP4_IMPL(0x005b5370, FUN_005b5370, "cdecl() -> void")
