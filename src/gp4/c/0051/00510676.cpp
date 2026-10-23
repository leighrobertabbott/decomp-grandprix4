#include <gp4/gp4.h>

// Snapshots four state dwords into the block at 0x00a69878 (from [0x00875228], [0x0087522c], [0x00875274] and
// [0x007ad818]) and runs the renderer pass 0x00493aa0. eax is left as the last dword copied; registers and flags
// come back as the callee leaves them.
// FUNCTION: GP4 0x00510676
void __cdecl FUN_00510676(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    GP4_GLOBAL(uint32_t, 0x00a69878) = GP4_GLOBAL(uint32_t, 0x00875228);
    GP4_GLOBAL(uint32_t, 0x00a6987c) = GP4_GLOBAL(uint32_t, 0x0087522c);
    GP4_GLOBAL(uint32_t, 0x00a69880) = GP4_GLOBAL(uint32_t, 0x00875274);
    c.eax = GP4_GLOBAL(uint32_t, 0x007ad818);
    GP4_GLOBAL(uint32_t, 0x00a69884) = c.eax;
    gp4::call_regs(0x00493aa0, c);
    *r = c;
}
GP4_IMPL(0x00510676, FUN_00510676, "regs(ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32; emu=skip:win32 GetAsyncKeyState")
