#include <gp4/gp4.h>

// Loads the four draw-node words (ebx, eax, ebp, ecx) from the (unaligned) dwords 0x008280dd..0x008280e9,
// inserts them into the sorted pool list with 0x00549db9 and then runs the post-and-sleep routine
// 0x00549e2c. ebx, eax, ebp and ecx keep the loaded values (both callees restore every register); the
// flags come from the last callee.
// FUNCTION: GP4 0x00533faa
void __cdecl FUN_00533faa(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.ebx = GP4_GLOBAL(uint32_t, 0x008280dd);
    c.eax = GP4_GLOBAL(uint32_t, 0x008280e1);
    c.ebp = GP4_GLOBAL(uint32_t, 0x008280e5);
    c.ecx = GP4_GLOBAL(uint32_t, 0x008280e9);
    gp4::call_regs(0x00549db9, c);
    gp4::call_regs(0x00549e2c, c);
    *r = c;
}
GP4_IMPL(0x00533faa, FUN_00533faa, "regs() -> (eax, ebx, ecx, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_00549db9+pool_00549db9; emu=skip:win32 PeekMessageA")
