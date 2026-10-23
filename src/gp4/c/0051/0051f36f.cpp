#include <gp4/gp4.h>
#include <gp4/flags.h>

// pushal wrapper: reads the map cursor with 0x0040c4c3 (edx:eax pair stored at 0x00a69878/0x00a6987c), looks up
// the cell class of that position with 0x0040c536 (stored at 0x00a69880), then runs the cloud surface update
// 0x004c8d40. popal restores every register; the flags are those 0x004c8d40 leaves.
// FUNCTION: GP4 0x0051f36f
void __cdecl FUN_0051f36f(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x0040c4c3, c);
    GP4_GLOBAL(uint32_t, 0x00a69878) = c.eax;
    GP4_GLOBAL(uint32_t, 0x00a6987c) = c.edx;
    gp4::call_regs(0x0040c536, c);
    GP4_GLOBAL(uint32_t, 0x00a69880) = c.eax;
    gp4::call_regs(0x004c8d40, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0051f36f, FUN_0051f36f, "regs(ebx:u32) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=map_0062aca4+map_0040c43b; gfields={0x00a51fd0:ptr[0x40500]:{0x8c:u32{=0}}}")
