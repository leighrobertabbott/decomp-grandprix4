#include <gp4/gp4.h>
#include <gp4/flags.h>

// pushal wrapper that selects the video/display mode state. [0x0087560c] = 0, [0x00679bfc] = [0x00679b7c],
// [0x007f9af8] = [0x009e1758]. When [0x00679bdc] is zero: [0x0095416a] = [0x00954164], [0x0066d7a4] =
// [0x00a6e21c] = 0, [0x00679d2c] = [0x00679d30], mode [0x00874f44] = 0. Otherwise [0x0095416a] = 0,
// [0x0066d7a4] = 0xc0, [0x00679d2c] = 0 and the mode is 9 (with [0x00a6e21c] = 0xc0) when the byte [0x007ad869]
// is set, else 2. Then [0x00875278] = 0x100, mode descriptor 0x00525f6b, [0x00874f48] = 0, viewport 0x00526020,
// [0x009e1778] = 0, command 0x3f through 0x00531f9c, [0x00852d94] = 0xc0 and [0x006f3b7a] = 0xff. popal restores
// every register; the flags are those the 0x00531f9c call leaves.
// FUNCTION: GP4 0x00524ce7
void __cdecl FUN_00524ce7(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    GP4_GLOBAL(uint16_t, 0x0087560c) = 0u;
    GP4_GLOBAL(uint32_t, 0x00679bfc) = GP4_GLOBAL(uint32_t, 0x00679b7c);
    c.eax = GP4_GLOBAL(uint32_t, 0x009e1758);
    GP4_GLOBAL(uint32_t, 0x007f9af8) = c.eax;

    const uint32_t gate = GP4_GLOBAL(uint32_t, 0x00679bdc);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(gate, 0u));
    if (gate != 0u) {
        GP4_GLOBAL(uint8_t, 0x0095416a) = 0u;
        GP4_GLOBAL(uint8_t, 0x0066d7a4) = 0xc0u;
        GP4_GLOBAL(uint32_t, 0x00679d2c) = 0u;
        const uint8_t sound = GP4_GLOBAL(uint8_t, 0x007ad869);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(sound, 0u));
        if (sound != 0u) {
            GP4_GLOBAL(uint32_t, 0x00874f44) = 9u;
            GP4_GLOBAL(uint8_t, 0x00a6e21c) = 0xc0u;
        } else {
            GP4_GLOBAL(uint32_t, 0x00874f44) = 2u;
        }
        GP4_GLOBAL(uint32_t, 0x00875278) = 0x100u;
    } else {
        const uint8_t al = GP4_GLOBAL(uint8_t, 0x00954164);
        c.eax = (c.eax & 0xffffff00u) | al;
        GP4_GLOBAL(uint8_t, 0x0095416a) = al;
        GP4_GLOBAL(uint8_t, 0x0066d7a4) = 0u;
        GP4_GLOBAL(uint8_t, 0x00a6e21c) = 0u;
        GP4_GLOBAL(uint32_t, 0x00679d2c) = GP4_GLOBAL(uint32_t, 0x00679d30);
        GP4_GLOBAL(uint32_t, 0x00874f44) = 0u;
        GP4_GLOBAL(uint32_t, 0x00875278) = 0x100u;
    }

    gp4::call_regs(0x00525f6b, c);
    GP4_GLOBAL(uint32_t, 0x00874f48) = 0u;
    gp4::call_regs(0x00526020, c);
    GP4_GLOBAL(uint8_t, 0x009e1778) = 0u;
    c.eax = 0x3fu;
    gp4::call_regs(0x00531f9c, c);
    GP4_GLOBAL(uint8_t, 0x00852d94) = 0xc0u;
    GP4_GLOBAL(uint8_t, 0x006f3b7a) = 0xffu;

    // popal: every register comes back, the flags stay.
    r->eflags = c.eflags;
}
GP4_IMPL(0x00524ce7, FUN_00524ce7, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=mode_00874f0c+mode_00526020; gfields={0x00874f4c*10/8:ptr[0x40]:{*bytes, 0:u32[2..4096], 4:u32[2..300], 8:i32[2..65536], 0xc:i32[1..65536], 0x18:u32{=0xffffffff,0,1,0x100}}, 0x00874f50*10/8:u32{=0xffffffff,0,1}, 0x00679bdc:u32{=0,1}, 0x007ad869:u8{=0,1}, 0x007a8ea6:i32{=480,600,768,1200}, 0x007a8ea2:u32{=640,800,1024,1600}, 0x008751a8:i32{=-1,0,1,3,8}, 0x00954224:i32{=-1,0,5,0x20}, 0x007ad844:u8{=0,0xff}}")
