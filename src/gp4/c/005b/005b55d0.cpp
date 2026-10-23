#include <gp4/gp4.h>

// atexit destructor of the static pool at 0x00b30498: runs the shared pool-teardown routine
// 0x005bbe60 on it (`mov ecx, 0xb30498; jmp 0x5bbe60`), which frees the block list.
// FUNCTION: GP4 0x005b55d0
void __cdecl FUN_005b55d0() {
    gp4::thiscall_<0x005bbe60, void>((void*)0x00b30498);
}
GP4_IMPL(0x005b55d0, FUN_005b55d0, "cdecl() -> void")
