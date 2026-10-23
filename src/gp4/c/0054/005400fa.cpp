#include <gp4/gp4.h>

// Dialog sequence (the fall-through target of 0x005400f3): 0x0054036e, the wait loop 0x0052cb10 with a
// count of 4, 0x0054036e again, [0x007ab020] = 0, 0x0054fbfb, then 0x0053c8c8 on the item at
// 0x00830634, [0x007ab020] = 3 and the final 0x0053f6d6. Registers and flags come straight back from
// the callees.
// FUNCTION: GP4 0x005400fa
void __cdecl FUN_005400fa(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x0054036e, c);
    c.eax = 4u;
    gp4::call_regs(0x0052cb10, c);
    gp4::call_regs(0x0054036e, c);
    GP4_GLOBAL(uint8_t, 0x007ab020) = 0u;
    gp4::call_regs(0x0054fbfb, c);
    c.esi = 0x00830634u;
    gp4::call_regs(0x0053c8c8, c);
    GP4_GLOBAL(uint8_t, 0x007ab020) = 3u;
    gp4::call_regs(0x0053f6d6, c);
    *r = c;
}
GP4_IMPL(0x005400fa, FUN_005400fa, "regs() -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32; emu=skip:win32 PeekMessageA")
