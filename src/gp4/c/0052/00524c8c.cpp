#include <gp4/gp4.h>
#include <gp4/flags.h>

// Display-mode reset with the flag byte cl = 0x80: enters the mode through 0x00524dc7, runs the sound
// update dispatcher 0x005188bc, clears the counters 0x00865c14 / 0x00852d64 / 0x0066d854 / 0x0066d848, sets
// the word 0x00852d68 to 0x6000, resets the four axis words (0x0051ffe2), clears 0x00852d5e / 0x00852d34 and
// sets 0x006f3b7a to 0xff. Only cl is changed (every callee restores the registers); the flags are those the
// sound dispatcher leaves.
// FUNCTION: GP4 0x00524c8c
void __cdecl FUN_00524c8c(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.ecx = (c.ecx & 0xffffff00u) | 0x80u;
    gp4::call_regs(0x00524dc7, c);
    gp4::call_regs(0x005188bc, c);
    GP4_GLOBAL(uint32_t, 0x00865c14) = 0u;
    GP4_GLOBAL(uint32_t, 0x00852d64) = 0u;
    GP4_GLOBAL(uint16_t, 0x00852d68) = 0x6000u;
    GP4_GLOBAL(uint32_t, 0x0066d854) = 0u;
    GP4_GLOBAL(uint32_t, 0x0066d848) = 0u;
    gp4::call_regs(0x0051ffe2, c);
    GP4_GLOBAL(uint8_t, 0x00852d5e) = 0u;
    GP4_GLOBAL(uint32_t, 0x00852d34) = 0u;
    GP4_GLOBAL(uint8_t, 0x006f3b7a) = 0xffu;

    r->ecx = c.ecx;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00524c8c, FUN_00524c8c, "regs(ecx:u32) -> (ecx, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=mode_00874f0c+mode_00526020+ptrtab_00524fa4+ptrs_006f2f6c+ring_00525205+pos_00525073; gfields={0x00874f4c*10/8:ptr[0x40]:{*bytes, 0:u32[2..4096], 4:u32[2..300], 8:i32[2..65536], 0xc:i32[1..65536], 0x18:u32{=0xffffffff,0,1,0x100}}, 0x00874f50*10/8:u32{=0xffffffff,0,1}, 0x007ad869:u8{=0,1}, 0x007a8ea6:i32{=480,600,768,1200}, 0x007a8ea2:u32{=640,800,1024,1600}, 0x008751a8:i32{=-1,0,1,3,8}, 0x00954224:i32{=-1,0,5,0x20}, 0x007ad844:u8{=0,0xff}, 0x0088f6e1:u8{=0,1}, 0x007ad868:u8{=0,1}}")
