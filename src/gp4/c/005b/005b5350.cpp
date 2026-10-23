#include <gp4/gp4.h>

// atexit destructor of the static pool at 0x00b2ec28: runs the shared pool-teardown routine
// 0x005b9640 on it (`mov ecx, 0xb2ec28; jmp 0x5b9640`), which frees the block list.
// FUNCTION: GP4 0x005b5350
void __cdecl FUN_005b5350() {
    gp4::thiscall_<0x005b9640, void>((void*)0x00b2ec28);
}
GP4_IMPL(0x005b5350, FUN_005b5350, "cdecl() -> void")
