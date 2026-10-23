#include <gp4/gp4.h>
#include <gp4/flags.h>

// Sound-effect pass of the frame update. Returns at once (flags of the `test`) when either of the bytes
// [0x0088f6e1] / [0x00852d6a] is set. Otherwise, inside pushal/popal (every register restored, the flags are those
// of the last flag writer): with [0x007ad868] set it runs 0x00519d72, 0x0051935b, 0x0051a7e0, 0x0051a87e and
// 0x0051f277; with [0x007ad868] clear and [0x0095404c] clear it runs 0x0051a729 and 0x0051915c.
// The callees see the entry registers and each other's leftovers, so one register block is threaded through them.
// FUNCTION: GP4 0x0051a78d
void __cdecl FUN_0051a78d(gp4::Regs* r) {
    const uint32_t paused = GP4_GLOBAL(uint8_t, 0x0088f6e1);
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(paused));
    if (paused != 0u) {
        return;
    }
    const uint32_t held = GP4_GLOBAL(uint8_t, 0x00852d6a);
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(held));
    if (held != 0u) {
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    const uint32_t mode = GP4_GLOBAL(uint8_t, 0x007ad868);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0u));
    if (mode != 0u) {
        gp4::call_regs(0x00519d72, c);
        gp4::call_regs(0x0051935b, c);
        gp4::call_regs(0x0051a7e0, c);
        gp4::call_regs(0x0051a87e, c);
        gp4::call_regs(0x0051f277, c);
    }

    const uint32_t mode2 = GP4_GLOBAL(uint8_t, 0x007ad868);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode2, 0u));
    if (mode2 == 0u) {
        const uint32_t quiet = GP4_GLOBAL(uint8_t, 0x0095404c);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(quiet));
        if (quiet == 0u) {
            gp4::call_regs(0x0051a729, c);
            gp4::call_regs(0x0051915c, c);
        }
    }

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0051a78d, FUN_0051a78d, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=carbg_0066fef0+list_0066fe3c+full_00518b09+chan_005188f5+chan_00518654+snd_00518758+state_00418d27+order_00418f8f+player_0040f8d9+box_00550798+sndrec_0051a78d+sndgate_0051a78d")
