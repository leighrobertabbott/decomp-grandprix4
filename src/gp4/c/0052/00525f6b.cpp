#include <gp4/gp4.h>
#include <gp4/flags.h>

// pushal wrapper that selects the display mode descriptor. The ten-dword block of the mode
// [0x00874f44] (pointer at 0x00874f4c + mode * 8) is copied to 0x00874f0c (rep movsd, the direction flag
// selects the stepping); the screen size [0x007a8ea2] / [0x007a8ea6] goes to 0x00875254, 0x0087524c and
// 0x00875250, and 0x00875264 = height * 0x168 / 0x1e0, 0x00875268 = 0x0087526c = height * 0x78 / 0x1e0
// (signed). A mode whose second dword (0x00874f50 + mode * 8) is -1 is rescaled by 0x00525eba. Then
// 0x005260cd (derived constants) and 0x00525e2d (view bounds) run, and when the byte [0x007ad869] is set
// [0x00875284] = 0, 0x00510c70 runs and [0x0087527c] / [0x00875280] take [0x00874f28] / [0x00874f2c].
// popal restores every register; the flags are those of the final `cmp byte` or of 0x00510c70.
// FUNCTION: GP4 0x00525f6b
void __cdecl FUN_00525f6b(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint32_t mode = GP4_GLOBAL(uint32_t, 0x00874f44);
    uint32_t src = GP4_ARRAY(uint32_t, 0x00874f4c)[mode * 2u];
    uint32_t dst = 0x00874f0cu;
    const uint32_t step = ((r->eflags & 0x400u) != 0u) ? 0xfffffffcu : 4u;
    for (uint32_t i = 0u; i != 10u; ++i) {
        GP4_FIELD(uint32_t, dst, 0) = GP4_FIELD(uint32_t, src, 0);
        src += step;
        dst += step;
    }

    const uint32_t width = GP4_GLOBAL(uint32_t, 0x007a8ea2);
    GP4_GLOBAL(uint32_t, 0x00875254) = width;
    GP4_GLOBAL(uint32_t, 0x0087524c) = width;
    const int32_t height = GP4_GLOBAL(int32_t, 0x007a8ea6);
    GP4_GLOBAL(int32_t, 0x00875250) = height;

    int32_t remainder;
    GP4_GLOBAL(int32_t, 0x00875264) = gp4::idiv64(static_cast<int64_t>(0x168) * height, 0x1e0, &remainder);
    const int32_t quarter = gp4::idiv64(static_cast<int64_t>(0x78) * height, 0x1e0, &remainder);
    GP4_GLOBAL(int32_t, 0x00875268) = quarter;
    GP4_GLOBAL(int32_t, 0x0087526c) = quarter;

    if (GP4_ARRAY(uint32_t, 0x00874f50)[GP4_GLOBAL(uint32_t, 0x00874f44) * 2u] == 0xffffffffu) {
        gp4::call_regs(0x00525eba, c);
    }
    gp4::call_regs(0x005260cd, c);
    gp4::call_regs(0x00525e2d, c);

    const uint8_t soundFlag = GP4_GLOBAL(uint8_t, 0x007ad869);
    uint32_t flags = gp4::flags::sub8(soundFlag, 0u);
    if (soundFlag != 0u) {
        GP4_GLOBAL(uint8_t, 0x00875284) = 0u;
        gp4::call_regs(0x00510c70, c);
        flags = c.eflags;
        GP4_GLOBAL(uint32_t, 0x0087527c) = GP4_GLOBAL(uint32_t, 0x00874f28);
        GP4_GLOBAL(uint32_t, 0x00875280) = GP4_GLOBAL(uint32_t, 0x00874f2c);
    }
    r->eflags = gp4::flags::merge(r->eflags, flags);
}
GP4_IMPL(0x00525f6b, FUN_00525f6b, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=mode_00874f0c; gfields={0x00874f44:u32{=0,1,2}, 0x00874f4c*3/8:ptr[0x40]:{*bytes, 0:u32[2..4096], 4:u32[2..300], 8:i32[2..65536], 0xc:i32[1..65536], 0x18:u32{=0xffffffff,0,1,0x100}}, 0x00874f50*3/8:u32{=0xffffffff,0,1}, 0x007ad869:u8{=0,1}, 0x007a8ea6:i32{=480,600,768,1200}, 0x007a8ea2:u32{=640,800,1024,1600}, 0x008751a8:i32{=-1,0,1,3,8}, 0x0095416a:u8{=0,1}, 0x00954224:i32{=-1,0,5,0x20}, 0x007ad844:u8{=0,0xff}}")
