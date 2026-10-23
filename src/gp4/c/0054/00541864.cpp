#include <gp4/gp4.h>
#include <gp4/flags.h>

// Sends the next block of the 0x300-byte block counter set up by 0x00541830: while the remaining byte count
// [0x00830840] is not zero, the block size [0x00830830] becomes min(remaining, 0x300), the packet routine
// 0x005403ca is run with al = 0xb, ebx = 0 and edx = -1, the follow-up 0x0052cb10 with eax = 1, the block index
// [0x00830834] is incremented and the block size is taken off the remaining count. eax comes back as the block
// size, ebx as 0 and edx as -1; the flags are those of the final subtraction (or of the zero test).
// FUNCTION: GP4 0x00541864
void __cdecl FUN_00541864(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint32_t remaining = GP4_GLOBAL(uint32_t, 0x00830840);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(remaining, 0u));
    if (remaining != 0u) {
        uint32_t size = remaining;
        if (size > 0x300u) {
            size = 0x300u;
        }
        GP4_GLOBAL(uint32_t, 0x00830830) = size;
        c.eax = (size & 0xffffff00u) | 0x0bu;
        c.ebx = 0u;
        c.edx = 0xffffffffu;
        gp4::call_regs(0x005403ca, c);
        c.eax = 1u;
        gp4::call_regs(0x0052cb10, c);
        GP4_GLOBAL(uint32_t, 0x00830834) = GP4_GLOBAL(uint32_t, 0x00830834) + 1u;
        c.eax = GP4_GLOBAL(uint32_t, 0x00830830);
        const uint32_t before = GP4_GLOBAL(uint32_t, 0x00830840);
        GP4_GLOBAL(uint32_t, 0x00830840) = before - c.eax;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(before, c.eax));
    }
    *r = c;
}
GP4_IMPL(0x00541864, FUN_00541864, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32) -> (eax, ebx, edx, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=pkt_00830010+blocks_0054045b+state_00541914; gfields={0x007ab014:u32, 0x0081e5bc:u32, 0x00830010:ptr[0x800]:bytes, 0x00830840:u32{=0,1,0x2ff,0x300,0x301,0x1000}}; emu=skip:win32 PeekMessageA")
