#include <gp4/gp4.h>

// atexit destructor of the static pool at 0x00b47724: runs the shared pool-teardown routine
// 0x005d9290 on it (`mov ecx, 0xb47724; jmp 0x5d9290`), which frees the block list.
// FUNCTION: GP4 0x005c2a10
void __cdecl FUN_005c2a10() {
    gp4::thiscall_<0x005d9290, void>((void*)0x00b47724);
}
GP4_IMPL(0x005c2a10, FUN_005c2a10, "cdecl() -> void")
