#include <gp4/gp4.h>
#include <gp4/flags.h>

// Classifies the current screen-mode code [0x00833f40] against two modes: the code the resolution
// [0x00ae6530] x [0x00ae6534] maps to (0x00504c60, called with the setting [0x007ad87c]; ecx) and the code
// the setting's table entry holds (0x00504cf0; edx). eax = 0 when it equals the first, 1 when it equals
// the second, else 2. ebx is the current code, ecx and edx the two modes; the flags are those of the
// last compare.
// FUNCTION: GP4 0x00532b22
void __cdecl FUN_00532b22(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint32_t first = gp4::stdcall_<0x00504c60, uint32_t>(GP4_GLOBAL(uint32_t, 0x007ad87c));
    const uint32_t second = gp4::stdcall_<0x00504cf0, uint32_t>(GP4_GLOBAL(uint32_t, 0x007ad87c));
    c.edx = second;
    c.ecx = first;
    gp4::call_regs(0x0054cb78, c);
    c.ebx = c.eax;
    uint32_t arith = gp4::flags::sub32(c.ebx, c.ecx);
    if (c.ebx == c.ecx) {
        c.eax = 0u;
    } else {
        arith = gp4::flags::sub32(c.ebx, c.edx);
        c.eax = (c.ebx == c.edx) ? 1u : 2u;
    }
    c.eflags = gp4::flags::merge(c.eflags, arith);
    *r = c;
}
GP4_IMPL(0x00532b22, FUN_00532b22, "regs() -> (eax, ebx, ecx, edx, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x007ad87c:u32[0..15], 0x00833f40:u32{=0x13,0x17,0x1c,0x1f,0x20}, 0x0066b9dc*16/0x24:u32{=0x13,0x17,0x1c,0x1f,0x20}, 0x00ae6530:u32{=0x200,0x280,0x320,0x400,0x500,0x640}, 0x00ae6534:u32{=0x180,0x1e0,0x258,0x300,0x400,0x4b0}}")
