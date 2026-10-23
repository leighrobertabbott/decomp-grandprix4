#include <gp4/gp4.h>
#include <gp4/flags.h>

// pushal wrapper that refreshes the per-node flag bits of the chain hanging off the block at 0x00840fd2 (the same
// walk 0x00529bf5 runs through 0x0053e58c, here with the 96-bit mask version 0x0053e526). The mask ebx:edx:eax is built
// from 24 groups of three bits, from the top group down: a group is 7 when its number (24 .. 1) is at least
// [0x0081d229] + 3, else 0. eax |= 3 when the byte 0x007a8e0f is 0xff, otherwise ebx |= 0x8800. popal restores every
// register; the flags that escape are those 0x0053e526 leaves.
// FUNCTION: GP4 0x00529c64
void __cdecl FUN_00529c64(gp4::Regs* r) {
    uint32_t low = 0u;
    uint32_t mid = 0u;
    uint32_t top = 0u;
    const uint32_t limit = static_cast<uint32_t>(GP4_GLOBAL(uint8_t, 0x0081d229)) + 3u;
    for (uint32_t group = 0x18u; group != 0u; --group) {
        if (group >= limit) {
            low |= 7u;
        }
        for (int step = 0; step < 3; ++step) {
            const uint32_t carryLow = low >> 31;
            low <<= 1;
            const uint32_t carryMid = mid >> 31;
            mid = (mid << 1) | carryLow;
            top = (top << 1) | carryMid;
        }
    }
    if (GP4_GLOBAL(uint8_t, 0x007a8e0f) == 0xffu) {
        low |= 3u;
    } else {
        top |= 0x8800u;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.eax = low;
    c.edx = mid;
    c.ebx = top;
    c.ecx = 0u;
    c.edi = 0u;
    c.esi = 0x00840fd2u;
    gp4::call_regs(0x0053e526, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00529c64, FUN_00529c64, "regs() -> (cf, pf, af, zf, sf, of); gfields={0x007a8e0f:u8{=0xff,0xff,0,1,0xfe}, 0x0081d229:u8{=0,1,5,0x10,0x15,0x16,0x17,0x18,0x20,0xff}}")
