#include <gp4/gp4.h>

typedef int(__stdcall* Fn_0055faf5)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);

// Forwards all eight of its stack arguments, unchanged and in order, to 0x0055faf5 (a library routine that
// pops its own arguments, ret 0x20), and returns that routine's result.
// FUNCTION: GP4 0x00464b20
int __cdecl FUN_00464b20(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7,
                         uint32_t a8) {
    return reinterpret_cast<Fn_0055faf5>(0x0055faf5)(a1, a2, a3, a4, a5, a6, a7, a8);
}
GP4_IMPL(0x00464b20, FUN_00464b20, "cdecl(nptr[16]:com=IDirect3DDevice8, u32[1..64], u32[1..64], u32[0..3], u32{=0,1,0xffffffff}, u32, u32, nptr[0x10]:bytes) -> i32")
