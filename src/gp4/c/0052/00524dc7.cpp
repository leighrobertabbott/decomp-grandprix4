#include <gp4/gp4.h>
#include <gp4/flags.h>

// pushal wrapper that enters a display mode with the flag byte cl: every register comes back
// unchanged (popal), only the flags the 0x00531f9c call leaves remain.
//   - [0x0095416a] = 0, [0x0066d7a4] = [0x00a6e21c] = cl, [0x0087560c] = 0, [0x00679bfc] = [0x00679c04];
//   - bit 0x20 of [0x00679bc8]: [0x00679bfc] = [0x00679bbc] and the bit is cleared; bit 0x10:
//     the word [0x0087560c] = the word [0x00679bc6] and the bit is cleared;
//   - [0x007f9af8] = [0x009e175c] (cl bit 0x40), else [0x009e1760] (bit 0x20), else [0x009e1764];
//     [0x00679d2c] = 0, then the lap-distance search 0x005251d5 runs with eax = that value;
//   - [0x006f3adc] &= ~4; the mode [0x00874f44] = 9 when the byte [0x007ad869] is set, else 2;
//     [0x00875278] = 0x100, mode descriptor 0x00525f6b, [0x00874f48] = 1, viewport 0x00526020;
//   - [0x0088ff34] = [0x0088ff38] = 0, [0x009e1778] = 0, command 0x40 (cl = 0x80 exactly) or 0x3f
//     through 0x00531f9c, [0x006f3b7a] = 0xff, [0x00852d94] = 0xc0.
// FUNCTION: GP4 0x00524dc7
void __cdecl FUN_00524dc7(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint8_t mode_byte = static_cast<uint8_t>(c.ecx);
    GP4_GLOBAL(uint8_t, 0x0095416a) = 0u;
    GP4_GLOBAL(uint8_t, 0x0066d7a4) = mode_byte;
    GP4_GLOBAL(uint8_t, 0x00a6e21c) = mode_byte;
    GP4_GLOBAL(uint16_t, 0x0087560c) = 0u;
    GP4_GLOBAL(uint32_t, 0x00679bfc) = GP4_GLOBAL(uint32_t, 0x00679c04);
    if ((GP4_GLOBAL(uint8_t, 0x00679bc8) & 0x20u) != 0u) {
        GP4_GLOBAL(uint32_t, 0x00679bfc) = GP4_GLOBAL(uint32_t, 0x00679bbc);
        GP4_GLOBAL(uint8_t, 0x00679bc8) &= 0xdfu;
    }
    if ((GP4_GLOBAL(uint8_t, 0x00679bc8) & 0x10u) != 0u) {
        GP4_GLOBAL(uint16_t, 0x0087560c) = GP4_GLOBAL(uint16_t, 0x00679bc6);
        GP4_GLOBAL(uint8_t, 0x00679bc8) &= 0xefu;
    }

    c.eax = GP4_GLOBAL(uint32_t, 0x009e1764);
    if ((GP4_GLOBAL(uint8_t, 0x0066d7a4) & 0x40u) != 0u) {
        c.eax = GP4_GLOBAL(uint32_t, 0x009e175c);
    } else if ((GP4_GLOBAL(uint8_t, 0x0066d7a4) & 0x20u) != 0u) {
        c.eax = GP4_GLOBAL(uint32_t, 0x009e1760);
    }
    GP4_GLOBAL(uint32_t, 0x007f9af8) = c.eax;
    GP4_GLOBAL(uint32_t, 0x00679d2c) = 0u;
    gp4::call_regs(0x005251d5, c);

    GP4_GLOBAL(uint32_t, 0x006f3adc) &= 0xfffffffbu;
    if (GP4_GLOBAL(uint8_t, 0x007ad869) == 0u) {
        GP4_GLOBAL(uint32_t, 0x00874f44) = 2u;
    } else {
        GP4_GLOBAL(uint32_t, 0x00874f44) = 9u;
    }
    GP4_GLOBAL(uint32_t, 0x00875278) = 0x100u;
    gp4::call_regs(0x00525f6b, c);
    GP4_GLOBAL(uint32_t, 0x00874f48) = 1u;
    gp4::call_regs(0x00526020, c);
    GP4_GLOBAL(uint32_t, 0x0088ff34) = 0u;
    GP4_GLOBAL(uint32_t, 0x0088ff38) = 0u;
    GP4_GLOBAL(uint8_t, 0x009e1778) = 0u;

    const uint8_t current = GP4_GLOBAL(uint8_t, 0x0066d7a4);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(current, 0x80u));
    c.eax = (current == 0x80u) ? 0x40u : 0x3fu;
    gp4::call_regs(0x00531f9c, c);

    GP4_GLOBAL(uint8_t, 0x006f3b7a) = 0xffu;
    GP4_GLOBAL(uint8_t, 0x00852d94) = 0xc0u;

    // popal: every register comes back, the flags stay.
    r->eflags = c.eflags;
}
GP4_IMPL(0x00524dc7, FUN_00524dc7, "regs(ecx:u32{0x80,0x80,0x40,0x20,0x60,0,1,0xc0,0xff,0x1234560}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=mode_00874f0c+mode_00526020+ptrtab_00524fa4+ptrs_006f2f6c+ring_00525205+pos_00525073; gfields={0x00874f4c*10/8:ptr[0x40]:{*bytes, 0:u32[2..4096], 4:u32[2..300], 8:i32[2..65536], 0xc:i32[1..65536], 0x18:u32{=0xffffffff,0,1,0x100}}, 0x00874f50*10/8:u32{=0xffffffff,0,1}, 0x007ad869:u8{=0,1}, 0x007a8ea6:i32{=480,600,768,1200}, 0x007a8ea2:u32{=640,800,1024,1600}, 0x008751a8:i32{=-1,0,1,3,8}, 0x00954224:i32{=-1,0,5,0x20}, 0x007ad844:u8{=0,0xff}}")
