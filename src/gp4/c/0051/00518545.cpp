#include <gp4/gp4.h>
#include <gp4/flags.h>

// Sample start/stop dispatcher (run by 0x0051f263). Nothing happens while the sound-off byte [0x0095404c] is set.
// Otherwise [0x0088fb8c] (the action taken) is cleared and the current sample index eax = [0x0088f6cc] is looked at:
//   * start mode [0x0088f6e0] != 0xff: a sample whose flag byte [0x0088fb28 + eax] has bit 7 set is checked against
//     the channel it maps to (0x0088f998 -> status table 0x0088f948). If that channel no longer plays it, the flag is
//     cleared. Otherwise the slot predicate 0x00518735 decides: CF set -> stop (0x00518538) and action 1; CF clear
//     -> the flag, the channel's bits in the masks 0x0088f704 / 0x0088f700 and its claim byte 0x0088f988 are cleared.
//   * start mode == 0xff: the same check; CF set -> ramps 0x00518654 and action 3, else (and in every other case
//     except the first arm above) the sample start 0x0051850a and action 2.
// eax comes back holding the sample index (the pushes and pops restore the rest); the flags are the last writer's:
// the `and`, the `btr` (CF = the old bit of 0x0088f700) or what the called routine leaves.
static inline uint32_t ClearBit(uint32_t* masks, uint32_t bit) {
    uint32_t* word = &masks[static_cast<int32_t>(bit) >> 5];
    const uint32_t old = (*word >> (bit & 31u)) & 1u;
    *word &= ~(1u << (bit & 31u));
    return old;
}

static __declspec(noinline) void StopSample(gp4::Regs& c) {
    gp4::call_regs(0x00518538, c);
    GP4_GLOBAL(uint8_t, 0x0088fb8c) = 1u;
}

static __declspec(noinline) void StartRamps(gp4::Regs& c) {
    gp4::call_regs(0x00518654, c);
    GP4_GLOBAL(uint8_t, 0x0088fb8c) = 3u;
}

// FUNCTION: GP4 0x00518545
void __cdecl FUN_00518545(gp4::Regs* r) {
    const uint32_t off = GP4_GLOBAL(uint8_t, 0x0095404c);
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(off));
    if (off != 0u) {
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    GP4_GLOBAL(uint8_t, 0x0088fb8c) = 0u;
    const uint32_t index = GP4_GLOBAL(uint32_t, 0x0088f6cc);
    c.eax = index;
    const uint32_t mode = GP4_GLOBAL(uint8_t, 0x0088f6e0);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
    const bool starting = (mode == 0xffu);

    uint8_t* flag_bytes = GP4_ARRAY(uint8_t, 0x0088fb28);
    const uint32_t flag = flag_bytes[index];
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(flag & 0x80u));
    if ((flag & 0x80u) != 0u) {
        const uint32_t channel = GP4_ARRAY(uint32_t, 0x0088f998)[index];
        const uint32_t playing = GP4_ARRAY(uint32_t, 0x0088f948)[channel];
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(index, playing));
        if (index != playing) {
            const uint32_t cleared = flag & 0x7fu;
            flag_bytes[index] = static_cast<uint8_t>(cleared);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(cleared));
        } else {
            gp4::Regs slot = c;
            slot.eax = channel;
            gp4::call_regs(0x00518735, slot);
            c.eflags = slot.eflags;
            if ((c.eflags & gp4::CF) != 0u) {
                if (starting) {
                    StartRamps(c);
                } else {
                    StopSample(c);
                }
                r->eax = index;
                r->eflags = gp4::flags::merge(r->eflags, c.eflags);
                return;
            }
            const uint32_t cleared = flag & 0x7fu;
            flag_bytes[index] = static_cast<uint8_t>(cleared);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(cleared));
            ClearBit(GP4_ARRAY(uint32_t, 0x0088f704), channel);
            const uint32_t old = ClearBit(GP4_ARRAY(uint32_t, 0x0088f700), channel);
            GP4_ARRAY(uint8_t, 0x0088f988)[channel] = 0u;
            c.eflags = (c.eflags & ~static_cast<uint32_t>(gp4::CF)) | old;
        }
    }

    if (starting) {
        gp4::call_regs(0x0051850a, c);
        GP4_GLOBAL(uint8_t, 0x0088fb8c) = 2u;
    }
    r->eax = index;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00518545, FUN_00518545, "regs(eax:u32) -> (eax, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=full_00518b09+chan_005188f5+chan_00518654+snd_00518758+sndsel_00518545")
