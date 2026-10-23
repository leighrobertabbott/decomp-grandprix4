#include <gp4/gp4.h>
#include <gp4/flags.h>

// Pit-lane / camera retry step. When bit 0 of the state byte [0x00852d5e] is clear: esi = [0x00679d30]
// (the selected car), and when 0x00408316 (car word +0xf0 minus the clock [0x0066d814]) is below 4000 the
// bit is set, 0x00510f1d runs and the deadline [0x0088f5ec] = [0x0066d814] + 2000. When the bit is set and
// the dword [0x007a9780] is zero: the key byte [0x0066d7a6] = 0x80, 0x00524b3d runs, the state byte is
// cleared unless [0x00a53ad0] is set with [0x00645950] == 2, and both words [0x0088f5ec]/[0x0088f5ee] =
// 0xffff. The registers and flags are those the callees and the last compare leave.
// FUNCTION: GP4 0x005244db
void __cdecl FUN_005244db(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    const uint8_t state = GP4_GLOBAL(uint8_t, 0x00852d5e);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(state & 1u));
    if ((state & 1u) == 0u) {
        c.esi = GP4_GLOBAL(uint32_t, 0x00679d30);
        gp4::call_regs(0x00408316, c);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 0xfa0u));
        if (static_cast<int32_t>(c.eax) < 0xfa0) {
            const uint8_t before = GP4_GLOBAL(uint8_t, 0x00852d5e);
            const uint8_t updated = static_cast<uint8_t>(before | 1u);
            GP4_GLOBAL(uint8_t, 0x00852d5e) = updated;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(updated));
            gp4::call_regs(0x00510f1d, c);
            GP4_GLOBAL(uint32_t, 0x0088f5ec) = GP4_GLOBAL(uint32_t, 0x0066d814);
            const uint32_t base = GP4_GLOBAL(uint32_t, 0x0088f5ec);
            GP4_GLOBAL(uint32_t, 0x0088f5ec) = base + 0x7d0u;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(base, 0x7d0u));
        }
    } else {
        const uint32_t hold = GP4_GLOBAL(uint32_t, 0x007a9780);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(hold));
        if (hold == 0u) {
            GP4_GLOBAL(uint8_t, 0x0066d7a6) = 0u;
            GP4_GLOBAL(uint8_t, 0x0066d7a6) = 0x80u;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(0x80u));
            gp4::call_regs(0x00524b3d, c);
            const uint32_t session = GP4_GLOBAL(uint32_t, 0x00a53ad0);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(session));
            if (session == 0u) {
                GP4_GLOBAL(uint8_t, 0x00852d5e) = 0u;
            } else {
                const uint32_t phase = GP4_GLOBAL(uint32_t, 0x00645950);
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(phase, 2u));
                if (phase != 2u) {
                    GP4_GLOBAL(uint8_t, 0x00852d5e) = 0u;
                }
            }
            GP4_GLOBAL(uint16_t, 0x0088f5ec) = 0xffffu;
            GP4_GLOBAL(uint16_t, 0x0088f5ee) = 0xffffu;
        }
    }

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x005244db, FUN_005244db, "regs() -> (eax, ecx, edx, esi, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=mode_00874f0c+mode_00526020+ptrtab_00524fa4+ptrs_006f2f6c+ring_00525205+pos_00525073+cars_0066fef0+key_00524a08+dw_00532d48; gfields={0x00874f4c*10/8:ptr[0x40]:{*bytes, 0:u32[2..4096], 4:u32[2..300], 8:i32[2..65536], 0xc:i32[1..65536], 0x18:u32{=0xffffffff,0,1,0x100}}, 0x00874f50*10/8:u32{=0xffffffff,0,1}, 0x007ad869:u8{=0,1}, 0x007a8ea6:i32{=480,600,768,1200}, 0x007a8ea2:u32{=640,800,1024,1600}, 0x008751a8:i32{=-1,0,1,3,8}, 0x00954224:i32{=-1,0,5,0x20}, 0x007ad844:u8{=0,0xff}, 0x0088f6e1:u8{=0,1}, 0x007ad868:u8{=0,1}, 0x00679d30:u32{=0x66fef0,0x67030c,0x670728,0x670b44}, 0x00852d34:u32{=0,0x66fef0,0x67030c,0x670728,0x670b44}, 0x0066d7a4:u8{=0,1,2,0x40,0x80,0xc0,0x20}, 0x00852d5e:u8{=0,1,2,3,4,0x10}, 0x0066d820:u32{=0x66fef0,0x67030c,0x670728,0x670b44}, 0x007a9780:u32{=0,0,1}}")
