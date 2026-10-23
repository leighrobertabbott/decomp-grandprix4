#include <gp4/gp4.h>
#include <gp4/flags.h>

// Loads a saved game state. After the pointer-to-offset rebase 0x00513982 the block of the buffer at
// [0x007a93e0] is restored by 0x005135be, and the output word [0x00954058] is cleared. Unless the game
// mode word [0x007c2e70] (part of the block just restored) is 3 or 4, the buffer is read on: 0x005135e5
// (game-state block), 0x0040b0c3 (returns the advanced source in eax, which becomes esi for) 0x00513853
// (replay rows), then the offset-to-pointer rebase 0x005139ed and 0x0051ff93, and the dword [0x0066d814]
// is copied to [0x00954058]. Registers and flags are whatever the last routine run leaves; the flags of
// the skipped paths are those of the `cmp word [0x007c2e70], 3` / `4` that decided.
// FUNCTION: GP4 0x0051392a
void __cdecl FUN_0051392a(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    gp4::call_regs(0x00513982, c);
    c.esi = GP4_GLOBAL(uint32_t, 0x007a93e0);
    gp4::call_regs(0x005135be, c);
    GP4_GLOBAL(uint32_t, 0x00954058) = 0u;

    const uint16_t mode = GP4_GLOBAL(uint16_t, 0x007c2e70);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub16(mode, 3u));
    if (mode != 3u) {
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub16(mode, 4u));
        if (mode != 4u) {
            gp4::call_regs(0x005135e5, c);
            gp4::call_regs(0x0040b0c3, c);
            c.esi = c.eax;
            gp4::call_regs(0x00513853, c);
            gp4::call_regs(0x005139ed, c);
            gp4::call_regs(0x0051ff93, c);
            GP4_GLOBAL(uint32_t, 0x00954058) = GP4_GLOBAL(uint32_t, 0x0066d814);
        }
    }
    *r = c;
}
GP4_IMPL(0x0051392a, FUN_0051392a, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=links_0066fef0+ptrs_0066d818+ring_00512d68+rows_0051361e+rows_005137cb; maxinsn=6000000; wall=1800; gfields={0x007a93e0:ptr[0x54000]:{0x155e0:u16{=0,1,3,3,4,4,5,8}, 0x155ec:u16[3..26], 0x162e0:u32{=0x100,0x200,0x300,0x400}, 0x22654:u32{=0,1,2,3}}, 0x00891504:u32, 0x0088f61c:i32[4..5], 0x0088f620:i32[5..7]}")
