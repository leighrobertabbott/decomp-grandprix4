#include <gp4/gp4.h>
#include <gp4/flags.h>

// pushal wrapper: unless the word [0x00852d8c] is non-zero, reads the map cursor with 0x0040c4c3 (edx:eax
// pair stored at 0x00a69878/0x00a6987c), looks up the cell class of that position with 0x0040c536
// (stored at 0x00a69880), then runs the cloud surface update 0x004c8d40. popal restores every register;
// the flags are those 0x004c8d40 leaves, or those of `cmp word [0x852d8c], 0` when the word is non-zero.
// FUNCTION: GP4 0x0051f391
void __cdecl FUN_0051f391(gp4::Regs* r) {
    const uint16_t gate = GP4_GLOBAL(uint16_t, 0x00852d8c);
    const uint32_t arith = gp4::flags::sub16(gate, 0u);
    if (gate != 0u) {
        r->eflags = gp4::flags::merge(r->eflags, arith);
        return;
    }
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.eflags = gp4::flags::merge(c.eflags, arith);
    gp4::call_regs(0x0040c4c3, c);
    GP4_GLOBAL(uint32_t, 0x00a69878) = c.eax;
    GP4_GLOBAL(uint32_t, 0x00a6987c) = c.edx;
    gp4::call_regs(0x0040c536, c);
    GP4_GLOBAL(uint32_t, 0x00a69880) = c.eax;
    gp4::call_regs(0x004c8d40, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0051f391, FUN_0051f391, "regs(ebx:u32) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=map_0062aca4+map_0040c43b; gfields={0x00a51fd0:ptr[0x40500]:{0x8c:u32{=0}}, 0x00852d8c:u16{=0,0,1,0x100}}")
