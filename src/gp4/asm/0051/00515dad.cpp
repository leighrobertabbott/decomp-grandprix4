#include <gp4/gp4.h>
#include <gp4/flags.h>

// Updates the blinking state of the 2-D overlay element row for a car record (esi). Two bit masks are built:
// the lit bits [0x00852d55] (0x08 when bit 4 of the record byte +0x83 is set, plus 0x10 when 0x00408194
// reports its carry) and the blink bits [0x00852d54] (0x0c, plus 0x30 on the carry, plus 0x3f when no lit
// bit is set but bit 4 of +0x8d or bit 5 of +0x82 is). With no lit bit and neither of those record flags the
// blink timer [0x00852d4c] and phase [0x00852d56] are cleared; otherwise when the timer is zero or has not
// run past [0x0066d814] it restarts at [0x0066d814] + 0x7d and the phase flips. The phase selects between
// the lit bits and the lit bits xor the blink bits (cl); a change from [0x0066d8ab] stores it there (and the
// whole ecx in [0x008660c4]) and redraws six elements (frame eax = 4..9, with bit 0 replaced by the next bit
// of cl; element record edx = 0..5, group ebp = 0x1e, ebx = 3) through the gate 0x0051d1d0, then marks
// [0x00954169] = 0xff. Otherwise nothing is redrawn.
// FUNCTION: GP4 0x00515dad
void __cdecl FUN_00515dad(gp4::Regs* r) {
    const uint32_t record = r->esi;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    GP4_GLOBAL(uint8_t, 0x00852d54) = 0;
    GP4_GLOBAL(uint8_t, 0x00852d55) = 0;
    if ((GP4_FIELD(uint8_t, record, 0x83) & 0x10u) != 0u) {
        GP4_GLOBAL(uint8_t, 0x00852d55) = 8;
        GP4_GLOBAL(uint8_t, 0x00852d54) = 0xc;
    }

    gp4::call_regs(0x00408194, c);
    if ((c.eflags & gp4::CF) != 0u) {
        GP4_GLOBAL(uint8_t, 0x00852d55) = static_cast<uint8_t>(GP4_GLOBAL(uint8_t, 0x00852d55) | 0x10u);
        GP4_GLOBAL(uint8_t, 0x00852d54) = static_cast<uint8_t>(GP4_GLOBAL(uint8_t, 0x00852d54) | 0x30u);
    }

    bool blinkTimer = true;
    if (GP4_GLOBAL(uint8_t, 0x00852d55) == 0u) {
        if ((GP4_FIELD(uint8_t, record, 0x8d) & 0x10u) == 0u && (GP4_FIELD(uint8_t, record, 0x82) & 0x20u) == 0u) {
            GP4_GLOBAL(uint32_t, 0x00852d4c) = 0;
            GP4_GLOBAL(uint8_t, 0x00852d56) = 0;
            blinkTimer = false;
        } else {
            GP4_GLOBAL(uint8_t, 0x00852d54) = static_cast<uint8_t>(GP4_GLOBAL(uint8_t, 0x00852d54) | 0x3fu);
        }
    }

    if (blinkTimer) {
        bool restart = true;
        const uint32_t timer = GP4_GLOBAL(uint32_t, 0x00852d4c);
        if (timer != 0u) {
            // neg eax; add eax, [0x66d814]; js: the timer is still ahead of the clock
            const uint32_t negated = 0u - timer;
            const uint32_t clock = GP4_GLOBAL(uint32_t, 0x0066d814);
            if (((negated + clock) & 0x80000000u) != 0u) {
                restart = false;
            }
        }
        if (restart) {
            GP4_GLOBAL(uint32_t, 0x00852d4c) = GP4_GLOBAL(uint32_t, 0x0066d814) + 0x7du;
            GP4_GLOBAL(uint8_t, 0x00852d56) = static_cast<uint8_t>(GP4_GLOBAL(uint8_t, 0x00852d56) ^ 1u);
        }
    }

    uint32_t cl = GP4_GLOBAL(uint8_t, 0x00852d55);
    if (GP4_GLOBAL(uint8_t, 0x00852d56) != 0u) {
        cl = (cl ^ GP4_GLOBAL(uint8_t, 0x00852d54)) & 0xffu;
    }
    c.ecx = (c.ecx & 0xffffff00u) | cl;
    const uint32_t previous = GP4_GLOBAL(uint8_t, 0x0066d8ab);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(cl, previous));
    if (cl == previous) {
        r->ecx = c.ecx;
        r->eflags = gp4::flags::merge(r->eflags, c.eflags);
        return;
    }

    GP4_GLOBAL(uint8_t, 0x0066d8ab) = static_cast<uint8_t>(cl);
    c.ebx = 3u;
    c.ebp = 0x1eu;
    c.edx = 0u;
    c.eax = 4u;
    GP4_GLOBAL(uint32_t, 0x008660c4) = c.ecx;
    do {
        const uint32_t frame = c.eax;
        c.eax &= 0xfeu;
        const uint32_t bit = cl & 1u;
        cl = (cl & 0xffu) >> 1;
        c.ecx = (c.ecx & 0xffffff00u) | cl;
        if (bit != 0u) {
            c.eax |= 1u;
        }
        gp4::call_regs(0x0051d1d0, c);
        c.eax = frame + 1u;
        c.edx += 1u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.edx, 6u));
    } while (c.edx != 6u);
    GP4_GLOBAL(uint8_t, 0x00954169) = 0xff;

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->ebp = c.ebp;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00515dad, FUN_00515dad, "regs(ecx:u32, esi:ptr[0x12a]:{0x82:u8{=0,0x20,0xff},0x83:u8{=0,0x10,0xff},0x8d:u8{=0,0x10,0xff},0x122:u8{=0,2,0xff}}) -> (eax, ebx, ecx, edx, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=gfx_0051d1df; gfields={0x00852d4c:u32{=0,100,200}, 0x0066d814:u32{=0,100,150,300}, 0x00852d56:u8{=0,1}, 0x0066d8ab:u8{=0,8,0x10,0x18,4,0x24,0x3f,0x3c,0x34,0x30,0xff}}")
