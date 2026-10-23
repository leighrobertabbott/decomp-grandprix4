#include <gp4/gp4.h>
#include <gp4/flags.h>

// HUD refresh (pushal/popal wrapper, called by 0x00524f38 while the HUD mode byte is 0x80). The cached object index
// [0x006f3b94] takes the current [0x00679bd8]. The overlay state is reset (0x005251d5, then [0x006f3c02],
// [0x006f3c00], [0x006f3c01] = 0 and bit 4 of [0x006f3adc] cleared) when the marker [0x006f3c00] is 0xff and the
// deadline [0x006f3b88] is nonzero and not later than the clock [0x0066d814] (the sum clock - deadline does not
// have its sign bit set), or when bit 4 of [0x006f3adc] is set. Bit 0 of [0x006f3adc] selects the update path:
// clear -> 0x00524fa4; set -> (bit 1 set and 0x00525073 clears CF and 0x00525018 sets CF: bit 7 of [0x0066d7a6]
// is raised around 0x00524fdc) then 0x00524f4b. When the object index changed during the update the dirty bytes
// [0x006f3b78] / [0x006f3b7a] become 0xff, [0x009e1778] and the pair [0x006f39a8] / [0x006f39ac] are cleared and
// 0x005254ac runs. Then 0x00525205, 0x00525595, 0x00525581, 0x0052513d run, bit 3 of [0x006f3adc] is cleared when
// [0x007c2ea9] is 0, the dirty byte [0x006f3b78] is ORed into [0x006f3b79], and when that byte is 0xff the dword
// [0x0088fba0] is copied to [0x0088fba4]. popal restores every register; the flags are those of the final
// `cmp al, 0xff`.
// FUNCTION: GP4 0x0052537b
void __cdecl FUN_0052537b(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    GP4_GLOBAL(uint8_t, 0x006f3b78) = 0u;
    c.eax = GP4_GLOBAL(uint32_t, 0x00679bd8);
    GP4_GLOBAL(uint32_t, 0x006f3b94) = c.eax;

    bool reset = false;
    const uint8_t marker = GP4_GLOBAL(uint8_t, 0x006f3c00);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(marker, 0xffu));
    if (marker == 0xffu) {
        const uint32_t deadline = GP4_GLOBAL(uint32_t, 0x006f3b88);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(deadline));
        if (deadline != 0u) {
            const uint32_t negated = 0u - deadline;
            const uint32_t clock = GP4_GLOBAL(uint32_t, 0x0066d814);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(negated, clock));
            reset = ((negated + clock) & 0x80000000u) == 0u;
        }
    }
    if (!reset) {
        const uint32_t bit = GP4_GLOBAL(uint32_t, 0x006f3adc) & 4u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(bit));
        reset = bit != 0u;
    }
    if (reset) {
        gp4::call_regs(0x005251d5, c);
        GP4_GLOBAL(uint8_t, 0x006f3c02) = 0u;
        const uint32_t cleared = GP4_GLOBAL(uint32_t, 0x006f3adc) & 0xfffffffbu;
        GP4_GLOBAL(uint32_t, 0x006f3adc) = cleared;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(cleared));
        GP4_GLOBAL(uint8_t, 0x006f3c00) = 0u;
        GP4_GLOBAL(uint8_t, 0x006f3c01) = 0u;
    }

    const uint32_t update = GP4_GLOBAL(uint32_t, 0x006f3adc) & 1u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(update));
    if (update != 0u) {
        const uint32_t sub = GP4_GLOBAL(uint32_t, 0x006f3adc) & 2u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(sub));
        if (sub != 0u) {
            gp4::call_regs(0x00525073, c);
            if ((c.eflags & gp4::flags::CF) == 0u) {
                gp4::call_regs(0x00525018, c);
                if ((c.eflags & gp4::flags::CF) != 0u) {
                    const uint8_t raised = static_cast<uint8_t>(GP4_GLOBAL(uint8_t, 0x0066d7a6) | 0x80u);
                    GP4_GLOBAL(uint8_t, 0x0066d7a6) = raised;
                    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(raised));
                    gp4::call_regs(0x00524fdc, c);
                    const uint8_t lowered = static_cast<uint8_t>(GP4_GLOBAL(uint8_t, 0x0066d7a6) & 0x7fu);
                    GP4_GLOBAL(uint8_t, 0x0066d7a6) = lowered;
                    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(lowered));
                }
            }
        }
        gp4::call_regs(0x00524f4b, c);
    } else {
        gp4::call_regs(0x00524fa4, c);
    }

    c.eax = GP4_GLOBAL(uint32_t, 0x00679bd8);
    const uint32_t cached = GP4_GLOBAL(uint32_t, 0x006f3b94);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, cached));
    if (c.eax != cached) {
        GP4_GLOBAL(uint8_t, 0x006f3b78) = 0xffu;
        GP4_GLOBAL(uint8_t, 0x006f3b7a) = 0xffu;
        GP4_GLOBAL(uint8_t, 0x009e1778) = 0u;
        GP4_GLOBAL(uint32_t, 0x006f39a8) = 0u;
        GP4_GLOBAL(uint32_t, 0x006f39ac) = 0u;
        gp4::call_regs(0x005254ac, c);
    }
    gp4::call_regs(0x00525205, c);
    gp4::call_regs(0x00525595, c);
    gp4::call_regs(0x00525581, c);
    gp4::call_regs(0x0052513d, c);

    const uint8_t gate = GP4_GLOBAL(uint8_t, 0x007c2ea9);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(gate, 0u));
    if (gate == 0u) {
        const uint32_t cleared = GP4_GLOBAL(uint32_t, 0x006f3adc) & 0xfffffff7u;
        GP4_GLOBAL(uint32_t, 0x006f3adc) = cleared;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(cleared));
    }

    const uint8_t dirty = static_cast<uint8_t>(GP4_GLOBAL(uint8_t, 0x006f3b79) | GP4_GLOBAL(uint8_t, 0x006f3b78));
    GP4_GLOBAL(uint8_t, 0x006f3b79) = dirty;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(dirty, 0xffu));
    if (dirty == 0xffu) {
        GP4_GLOBAL(uint32_t, 0x0088fba4) = GP4_GLOBAL(uint32_t, 0x0088fba0);
    }
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0052537b, FUN_0052537b, "regs(ecx:u32) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=ptr_00679d30+gate_00524f4b+ptrtab_00524fa4+ptrs_006f2f6c+ring_00525205+pos_00525073+state_0040f5f3+list_0066fe3c+tabs_00525595+state_0044334d+lap_0043b482+scan_00409aec+state_0062d1b4+objs_00524f38+clock_0066d814; gfields={0x006f3adc:u32{=3,3,3,0,1,2,4,5,8,0xf,0x13}, 0x0066ff0c*22/0x41c:u32{=0x8943a0,0x894500,0x894660,0x8947c0,0x894920,0x894a80,0x894be0,0x894d40,0x894ea0,0x895000,0x895160,0x8952c0,0x895420,0,0xffffffff}, 0x006f3b88:u32{=0,1,5,0xff00,0x10000,0xfffff}, 0x006f3b79:u8{0xff,0xff,0,0x0f}, 0x007c2ea9:u8{=0,1}, 0x0066d7a6:u8}")
