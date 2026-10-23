#include <gp4/gp4.h>

// atexit destructor of the static pool at 0x00b47724: runs the shared pool-teardown routine
// 0x005d9280 on it (`mov ecx, 0xb47724; jmp 0x5d9280`), which frees the block list.
// FUNCTION: GP4 0x005c29f0
void __cdecl FUN_005c29f0() {
    gp4::thiscall_<0x005d9280, void>((void*)0x00b47724);
}
GP4_IMPL(0x005c29f0, FUN_005c29f0, "cdecl() -> void")
