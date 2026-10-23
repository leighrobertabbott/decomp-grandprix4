#include <gp4/gp4.h>
#include <gp4/flags.h>

// Selects one of two sets of four edge offsets by the byte [0x007ad844] (0xff picks the second set,
// 0x00934f44..50, with the pair 3/2 in 0x009e7f0c/10; anything else the first set, 0x00934f34..40, with
// the pair 1/0), marks [0x009e7f14] = 1 and builds the four bounds 0x00934f54 = [0x008751e8] + o1,
// 0x00934f58 = [0x008751e4] - o2, 0x00934f5c = [0x008751e0] + o3, 0x00934f60 = [0x008751dc] - o4.
// eax is left with the last difference and the flags are those of the last `sub`.
// FUNCTION: GP4 0x005500b0
void __cdecl FUN_005500b0(gp4::Regs* r) {
    uint32_t o1;
    uint32_t o2;
    uint32_t o3;
    uint32_t o4;
    if (GP4_GLOBAL(uint8_t, 0x007ad844) == 0xffu) {
        GP4_GLOBAL(uint32_t, 0x009e7f0c) = 3u;
        GP4_GLOBAL(uint32_t, 0x009e7f10) = 2u;
        GP4_GLOBAL(uint32_t, 0x009e7f14) = 1u;
        o1 = GP4_GLOBAL(uint32_t, 0x00934f44);
        o2 = GP4_GLOBAL(uint32_t, 0x00934f48);
        o3 = GP4_GLOBAL(uint32_t, 0x00934f4c);
        o4 = GP4_GLOBAL(uint32_t, 0x00934f50);
    } else {
        GP4_GLOBAL(uint32_t, 0x009e7f0c) = 1u;
        GP4_GLOBAL(uint32_t, 0x009e7f10) = 0u;
        GP4_GLOBAL(uint32_t, 0x009e7f14) = 1u;
        o1 = GP4_GLOBAL(uint32_t, 0x00934f34);
        o2 = GP4_GLOBAL(uint32_t, 0x00934f38);
        o3 = GP4_GLOBAL(uint32_t, 0x00934f3c);
        o4 = GP4_GLOBAL(uint32_t, 0x00934f40);
    }
    GP4_GLOBAL(uint32_t, 0x00934f54) = GP4_GLOBAL(uint32_t, 0x008751e8) + o1;
    GP4_GLOBAL(uint32_t, 0x00934f58) = GP4_GLOBAL(uint32_t, 0x008751e4) - o2;
    GP4_GLOBAL(uint32_t, 0x00934f5c) = GP4_GLOBAL(uint32_t, 0x008751e0) + o3;
    const uint32_t top = GP4_GLOBAL(uint32_t, 0x008751dc);
    const uint32_t last = top - o4;
    GP4_GLOBAL(uint32_t, 0x00934f60) = last;

    r->eax = last;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(top, o4));
}
GP4_IMPL(0x005500b0, FUN_005500b0, "regs() -> (eax, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x007ad844:u8{=0,1,0xff}}")
