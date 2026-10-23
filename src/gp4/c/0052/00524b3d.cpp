#include <gp4/gp4.h>
#include <gp4/flags.h>

// pushal wrapper that re-selects the viewed car and re-enters a display mode. Every register comes back
// (popal), so only the flags change: those of `and eax, 0` on success, of `or eax, -1` when the key
// walk 0x00524a08 fails (CF set).
//   - [0x00866e8e] = [0x0066d7a4] (the old mode byte), word [0x00679bce] = 0x16 (walk length);
//   - when the key byte [0x0066d7a6] is nonzero, 0x00524a08 runs with esi = [0x00679d30] (selected car)
//     and cl = [0x0066d7a4]; CF set aborts at once. The (possibly new) esi is stored back to [0x00679d30];
//   - key bit 0 runs 0x0048caf0; then the mode is entered through 0x00524dc7 (cl > 1, or [0x00a53ad0] set
//     with [0x00645950] == 1) or 0x00524ce7;
//   - [0x00852d48] = [0x0066d814] + 0xdac, counters 0x00865c14 / 0x00852d64 / 0x0066d854 / 0x0066d848
//     cleared, word [0x00852d68] = 0x6000;
//   - when the mode byte changed outside bit 0x40: [0x00852d90] = 0, [0x00852dbc] = [0x00852dc0] = 0 and
//     [0x006f3b7c] = 0xff;
//   - when [0x007ad868] is set: 0x005188bc and 0x00518479; then 0x0051ff9e; [0x00852d5e] is cleared when it
//     is set, its low two bits are clear and esi differs from [0x00852d34]; [0x006f3b7a] = 0xff and the word
//     [0x0066d7a8] = 0.
// FUNCTION: GP4 0x00524b3d
void __cdecl FUN_00524b3d(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint8_t old_mode = GP4_GLOBAL(uint8_t, 0x0066d7a4);
    c.eax = (c.eax & 0xffffff00u) | old_mode;
    GP4_GLOBAL(uint8_t, 0x00866e8e) = old_mode;
    GP4_GLOBAL(uint16_t, 0x00679bce) = 0x16u;
    c.esi = GP4_GLOBAL(uint32_t, 0x00679d30);
    c.ecx = (c.ecx & 0xffffff00u) | GP4_GLOBAL(uint8_t, 0x0066d7a4);

    const uint8_t key = GP4_GLOBAL(uint8_t, 0x0066d7a6);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(key));
    if (key != 0u) {
        gp4::call_regs(0x00524a08, c);
        if ((c.eflags & gp4::CF) != 0u) {
            // or eax, -1 ; popal ; ret
            r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic32(0xffffffffu));
            return;
        }
    }
    GP4_GLOBAL(uint32_t, 0x00679d30) = c.esi;

    const uint8_t key2 = GP4_GLOBAL(uint8_t, 0x0066d7a6);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(key2 & 1u));
    if ((key2 & 1u) != 0u) {
        gp4::Regs s = c;
        gp4::call_regs(0x0048caf0, s);
    }

    const uint8_t cl = static_cast<uint8_t>(c.ecx);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(cl, 1u));
    if (cl > 1u) {
        const uint32_t session = GP4_GLOBAL(uint32_t, 0x00a53ad0);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(session));
        if (session != 0u) {
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(GP4_GLOBAL(uint32_t, 0x00645950), 1u));
        }
        gp4::call_regs(0x00524dc7, c);
    } else {
        const uint32_t session = GP4_GLOBAL(uint32_t, 0x00a53ad0);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(session));
        if (session == 0u) {
            gp4::call_regs(0x00524ce7, c);
        } else {
            const uint32_t phase = GP4_GLOBAL(uint32_t, 0x00645950);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(phase, 1u));
            if (phase == 1u) {
                gp4::call_regs(0x00524dc7, c);
            } else {
                gp4::call_regs(0x00524ce7, c);
            }
        }
    }

    GP4_GLOBAL(uint32_t, 0x00852d48) = GP4_GLOBAL(uint32_t, 0x0066d814);
    {
        const uint32_t before = GP4_GLOBAL(uint32_t, 0x00852d48);
        GP4_GLOBAL(uint32_t, 0x00852d48) = before + 0xdacu;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(before, 0xdacu));
    }
    GP4_GLOBAL(uint32_t, 0x00865c14) = 0u;
    GP4_GLOBAL(uint32_t, 0x00852d64) = 0u;
    GP4_GLOBAL(uint16_t, 0x00852d68) = 0x6000u;
    GP4_GLOBAL(uint32_t, 0x0066d854) = 0u;
    GP4_GLOBAL(uint32_t, 0x0066d848) = 0u;

    const uint8_t changed = static_cast<uint8_t>((GP4_GLOBAL(uint8_t, 0x0066d7a4) ^ GP4_GLOBAL(uint8_t, 0x00866e8e)) & 0xbfu);
    c.eax = (c.eax & 0xffffff00u) | changed;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(changed));
    if (changed != 0u) {
        GP4_GLOBAL(uint8_t, 0x00852d90) = 0u;
        GP4_GLOBAL(uint32_t, 0x00852dbc) = 0u;
        GP4_GLOBAL(uint32_t, 0x00852dc0) = 0u;
        GP4_GLOBAL(uint8_t, 0x006f3b7c) = 0xffu;
    }

    const uint8_t sound = GP4_GLOBAL(uint8_t, 0x007ad868);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(sound, 0u));
    if (sound != 0u) {
        gp4::call_regs(0x005188bc, c);
        gp4::call_regs(0x00518479, c);
    }
    gp4::call_regs(0x0051ff9e, c);

    const uint8_t pending = GP4_GLOBAL(uint8_t, 0x00852d5e);
    if (pending != 0u && c.esi != GP4_GLOBAL(uint32_t, 0x00852d34) && (pending & 3u) == 0u) {
        GP4_GLOBAL(uint8_t, 0x00852d5e) = 0u;
    }
    GP4_GLOBAL(uint8_t, 0x006f3b7a) = 0xffu;
    GP4_GLOBAL(uint16_t, 0x0066d7a8) = 0u;

    // and eax, 0 ; popal ; ret
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic32(0u));
}
GP4_IMPL(0x00524b3d, FUN_00524b3d, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=mode_00874f0c+mode_00526020+ptrtab_00524fa4+ptrs_006f2f6c+ring_00525205+pos_00525073+cars_0066fef0+key_00524a08; gfields={0x00874f4c*10/8:ptr[0x40]:{*bytes, 0:u32[2..4096], 4:u32[2..300], 8:i32[2..65536], 0xc:i32[1..65536], 0x18:u32{=0xffffffff,0,1,0x100}}, 0x00874f50*10/8:u32{=0xffffffff,0,1}, 0x007ad869:u8{=0,1}, 0x007a8ea6:i32{=480,600,768,1200}, 0x007a8ea2:u32{=640,800,1024,1600}, 0x008751a8:i32{=-1,0,1,3,8}, 0x00954224:i32{=-1,0,5,0x20}, 0x007ad844:u8{=0,0xff}, 0x0088f6e1:u8{=0,1}, 0x007ad868:u8{=0,1}, 0x00679d30:u32{=0x66fef0,0x67030c,0x670728,0x670b44}, 0x00852d34:u32{=0,0x66fef0,0x67030c,0x670728,0x670b44}, 0x0066d7a6:u8{=0,1,0x10,8,0x20,4,2,0x40,0x80,0xc0,0xff,0x30,0x84}, 0x0066d7a4:u8{=0,1,2,0x40,0x80,0xc0,0x20}, 0x00852d5e:u8{=0,1,2,3,4,0x10}, 0x0066d820:u32{=0x66fef0,0x67030c,0x670728,0x670b44}}")
