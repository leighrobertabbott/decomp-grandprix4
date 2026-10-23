#include <gp4/gp4.h>
#include <gp4/flags.h>

// Per-frame car sound triggers (called by the sound frame driver 0x0051a78d). pushal/popal: every register is
// kept; the flags are those of the last flag writer (the replay test, the mute test or 0x0051ace6).
// Unless byte [0x0066d7a4] is 0x80 or the pause byte [0x00852d6a] is set, the snapshot record of the selected car
// (ebx = 0x00418901([0x00679d30]), 0xa8-byte records at 0x00625abc) drives eight sample blocks. Each block, gated
// by the pause byte again, stores its sample in [0x0088f6cc] and, when its own flag byte is set or the sample's
// flag byte [0x0088fb28 + sample] has bit 7, asks 0x0051f27f whether the sample is loaded (CF); loaded:
// [0x0088fbac] = -1, [0x0088f6e0] = the flag byte and, for flag 0xff, [0x0088f6d0] = level * 2,
// [0x0088f6d4] = target, [0x0088f6d8] = rate (0xa000 unless byte [0x007ab185] is 0xff); then 0x0051f263.
//   bit 0 of [ebx]: sample 0xf, level from ([ebx+8] >> 8) clamped 0x10..0x200, << 5, * load [0x0088fc68], << 5,
//                   * volume [0x0088f6f0] (Q14, at most 0x4000); load = (sum of [ebx+0x38..0x44]) >> 10;
//   bit 1:          sample 0x11, the same with 0x800 and << 3;
//   bit 2:          sample 0xd (pair balance of the wheels with +0x68.. == 1, pitch from [ebx+8]) and
//                   sample 0x10 (level from [ebx+0x8c]);
//   bit 4 / bit 5:  per-wheel sums 0x0088fbcc..0x0088fbd8 of |terms| from [ebx+0x48..] / [ebx+0x58..] give the
//                   samples 7 and 0x1e / 8 and 0x1f;
// then 0x0051a989 and 0x0051ace6 run with the record.
namespace {

inline uint32_t MulShr14(uint32_t a, uint32_t b, uint32_t* high) {
    const int64_t product = static_cast<int64_t>(static_cast<int32_t>(a)) * static_cast<int32_t>(b);
    *high = static_cast<uint32_t>(static_cast<uint64_t>(product) >> 32);
    return static_cast<uint32_t>(static_cast<uint64_t>(product) >> 14);
}

inline uint32_t MulShr18(uint32_t a, uint32_t b, uint32_t* high) {
    const int64_t product = static_cast<int64_t>(static_cast<int32_t>(a)) * static_cast<int32_t>(b);
    *high = static_cast<uint32_t>(static_cast<uint64_t>(product) >> 32);
    return static_cast<uint32_t>(static_cast<uint64_t>(product) >> 18);
}

inline uint32_t ClampHigh(uint32_t v, int32_t high) {
    return (static_cast<int32_t>(v) > high) ? static_cast<uint32_t>(high) : v;
}

inline uint32_t ClampRange(uint32_t v, int32_t high) {
    if (static_cast<int32_t>(v) > high) {
        v = static_cast<uint32_t>(high);
    }
    if (static_cast<int32_t>(v) < 0) {
        v = 0u;
    }
    return v;
}

// ([rec+8] >> 8) clamped to low..high (below low: 0).
inline uint32_t Speed(uint32_t rec, int32_t low, int32_t high) {
    uint32_t v = GP4_FIELD(uint32_t, rec, 8) >> 8;
    if (static_cast<int32_t>(v) < low) {
        v = 0u;
    }
    return ClampHigh(v, high);
}

// One sample block: eax is pushed before and popped after it, every other register is kept by the callees.
void Trigger(gp4::Regs& c, uint32_t sample, uint8_t armed, uint32_t level, uint32_t target, uint32_t rate) {
    const uint32_t saved = c.eax;
    const uint8_t muted = GP4_GLOBAL(uint8_t, 0x00852d6a);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(muted));
    if (muted != 0u) {
        return;
    }
    GP4_GLOBAL(uint32_t, 0x0088f6cc) = sample;
    c.eax = sample;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(armed, 0u));
    if (armed == 0u) {
        const uint8_t pending = static_cast<uint8_t>(GP4_ARRAY(uint8_t, 0x0088fb28)[sample] & 0x80u);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(pending));
        if (pending == 0u) {
            c.eax = saved;
            return;
        }
    }
    gp4::call_regs(0x0051f27f, c);
    if ((c.eflags & gp4::CF) == 0u) {
        c.eax = saved;
        return;
    }
    GP4_GLOBAL(uint32_t, 0x0088fbac) = 0xffffffffu;
    c.eax = (c.eax & 0xffffff00u) | armed;
    GP4_GLOBAL(uint8_t, 0x0088f6e0) = armed;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(armed, 0xffu));
    if (armed == 0xffu) {
        GP4_GLOBAL(uint32_t, 0x0088f6d0) = level << 1;
        GP4_GLOBAL(uint32_t, 0x0088f6d4) = target;
        const uint8_t mode = GP4_GLOBAL(uint8_t, 0x007ab185);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
        c.eax = (mode == 0xffu) ? rate : 0xa000u;
        GP4_GLOBAL(uint32_t, 0x0088f6d8) = c.eax;
    }
    gp4::call_regs(0x0051f263, c);
    c.eax = saved;
}

// Per-wheel sums: wheel k (0, 1 front; 2, 3 rear) with bit 0 of +0x78 clear, +0x68 zero and a nonzero term
// [rec+field+4k] adds |((term * gain) >> 14) * [rec+0x38+4k] >> 18| to the near (+0x28 below 0x20) or far sum.
void SumWheels(gp4::Regs& c, uint32_t rec, uint32_t field, uint32_t gain) {
    for (uint32_t wheel = 0u; wheel != 4u; ++wheel) {
        c.ecx = wheel;
        if ((GP4_FIELD(uint32_t, rec, 0x78u + wheel * 4u) & 1u) != 0u) {
            continue;
        }
        if (GP4_FIELD(uint32_t, rec, 0x68u + wheel * 4u) != 0u) {
            continue;
        }
        uint32_t term = GP4_FIELD(uint32_t, rec, field + wheel * 4u);
        c.eax = term;
        if (term == 0u) {
            continue;
        }
        uint32_t high;
        term = MulShr14(term, gain, &high);
        term = MulShr18(term, GP4_FIELD(uint32_t, rec, 0x38u + wheel * 4u), &high);
        c.edx = high;
        if (static_cast<int32_t>(term) < 0) {
            term = 0u - term;
        }
        c.eax = term;
        const bool far_side = static_cast<int32_t>(GP4_FIELD(uint32_t, rec, 0x28u + wheel * 4u)) >= 0x20;
        if (wheel < 2u) {
            if (far_side) {
                GP4_GLOBAL(uint32_t, 0x0088fbd4) += term;
            } else {
                GP4_GLOBAL(uint32_t, 0x0088fbcc) += term;
            }
        } else {
            if (far_side) {
                GP4_GLOBAL(uint32_t, 0x0088fbd8) += term;
            } else {
                GP4_GLOBAL(uint32_t, 0x0088fbd0) += term;
            }
        }
    }
    c.ecx = 4u;
}

// (0x140 * part) / sum (sum 0 replaced by 1, left in ecx; the remainder in edx), clamped to 0..0x140.
uint32_t Ratio(gp4::Regs& c, uint32_t sum, uint32_t part) {
    const int64_t dividend = static_cast<int64_t>(0x140) * static_cast<int32_t>(part);
    if (sum == 0u) {
        sum = 1u;
    }
    c.ecx = sum;
    int32_t remainder;
    const int32_t quotient = gp4::idiv64(dividend, static_cast<int32_t>(sum), &remainder);
    c.edx = static_cast<uint32_t>(remainder);
    return ClampRange(static_cast<uint32_t>(quotient), 0x140);
}

}  // namespace

// FUNCTION: GP4 0x00519d72
void __cdecl FUN_00519d72(gp4::Regs* r) {
    const uint8_t replay = GP4_GLOBAL(uint8_t, 0x0066d7a4);
    if (replay == 0x80u) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(replay, 0x80u));
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.esi = GP4_GLOBAL(uint32_t, 0x00679d30);
    const uint8_t paused = GP4_GLOBAL(uint8_t, 0x00852d6a);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(paused));
    if (paused != 0u) {
        r->eflags = c.eflags;
        return;
    }

    gp4::call_regs(0x00418901, c);
    const uint32_t rec = c.eax;
    c.ebx = rec;
    uint32_t high;

    const uint32_t load = static_cast<uint32_t>(
        static_cast<int32_t>(GP4_FIELD(uint32_t, rec, 0x38) + GP4_FIELD(uint32_t, rec, 0x3c) +
                             GP4_FIELD(uint32_t, rec, 0x40) + GP4_FIELD(uint32_t, rec, 0x44)) >> 10);
    GP4_GLOBAL(uint32_t, 0x0088fc68) = load;
    c.eax = load;

    // sample 0xf
    c.ecx = 0u;
    GP4_GLOBAL(uint8_t, 0x0088fbb8) = 0u;
    if ((GP4_FIELD(uint32_t, rec, 0) & 1u) != 0u) {
        GP4_GLOBAL(uint8_t, 0x0088fbb8) = 0xffu;
        uint32_t level = MulShr14(Speed(rec, 0x10, 0x200) << 5, GP4_GLOBAL(uint32_t, 0x0088fc68), &high);
        level = MulShr14(level << 5, GP4_GLOBAL(uint32_t, 0x0088f6f0), &high);
        c.edx = high;
        level = ClampHigh(level, 0x4000);
        c.eax = level;
        c.ecx = level;
    }
    Trigger(c, 0xfu, GP4_GLOBAL(uint8_t, 0x0088fbb8), c.ecx, 0x40000u, 0xa000u);

    // sample 0x11
    c.ecx = 0u;
    GP4_GLOBAL(uint8_t, 0x0088fbb8) = 0u;
    if ((GP4_FIELD(uint32_t, rec, 0) & 2u) != 0u) {
        GP4_GLOBAL(uint8_t, 0x0088fbb8) = 0xffu;
        uint32_t level = MulShr14(Speed(rec, 0x10, 0x800) << 3, GP4_GLOBAL(uint32_t, 0x0088fc68), &high);
        level = MulShr14(level << 5, GP4_GLOBAL(uint32_t, 0x0088f6f0), &high);
        c.edx = high;
        level = ClampHigh(level, 0x4000);
        c.eax = level;
        c.ecx = level;
    }
    Trigger(c, 0x11u, GP4_GLOBAL(uint8_t, 0x0088fbb8), c.ecx, 0x80000u, 0xa000u);

    // sample 0xd
    c.ecx = 0u;
    GP4_GLOBAL(uint8_t, 0x0088fbb8) = 0u;
    if ((GP4_FIELD(uint32_t, rec, 0) & 4u) != 0u) {
        GP4_GLOBAL(uint8_t, 0x0088fbb8) = 0xffu;
        uint32_t front = 0u;
        uint32_t rear = 0u;
        if (GP4_FIELD(uint32_t, rec, 0x68) == 1u) {
            front += GP4_FIELD(uint32_t, rec, 0x38);
        }
        if (GP4_FIELD(uint32_t, rec, 0x6c) == 1u) {
            rear += GP4_FIELD(uint32_t, rec, 0x3c);
        }
        if (GP4_FIELD(uint32_t, rec, 0x70) == 1u) {
            front += GP4_FIELD(uint32_t, rec, 0x40);
        }
        if (GP4_FIELD(uint32_t, rec, 0x74) == 1u) {
            rear += GP4_FIELD(uint32_t, rec, 0x44);
        }
        const uint32_t balance = Ratio(c, front + rear, rear) << 8;
        uint32_t level = MulShr14(Speed(rec, 0x200, 0x2000) << 1, GP4_GLOBAL(uint32_t, 0x0088fc28), &high);
        level = MulShr14(level, GP4_GLOBAL(uint32_t, 0x0088f6f0), &high);
        c.eax = level;
        c.ecx = level;
        c.edx = balance;
        uint32_t pitch = ((GP4_FIELD(uint32_t, rec, 8) >> 8) >> 4) + 0x7d0u;
        pitch = ClampHigh(pitch, 0xfa0);
        c.edi = pitch << 8;
    }
    Trigger(c, 0xdu, GP4_GLOBAL(uint8_t, 0x0088fbb8), c.ecx, c.edi, c.edx);

    // sample 0x10
    c.ecx = 0u;
    GP4_GLOBAL(uint8_t, 0x0088fbb8) = 0u;
    if ((GP4_FIELD(uint32_t, rec, 0) & 4u) != 0u) {
        GP4_GLOBAL(uint8_t, 0x0088fbb8) = 0xffu;
        uint32_t level = MulShr14(Speed(rec, 0x10, 0x200) << 4, GP4_FIELD(uint32_t, rec, 0x8c), &high);
        level = ClampHigh(level, 0x2d00);
        level = MulShr14(level, GP4_GLOBAL(uint32_t, 0x0088f6f0), &high);
        c.eax = level;
        c.ecx = level;
    }
    c.edx = 0x36000u;
    Trigger(c, 0x10u, GP4_GLOBAL(uint8_t, 0x0088fbb8), c.ecx, c.edx, 0xa000u);

    // samples 7 and 0x1e
    GP4_GLOBAL(uint8_t, 0x0088fbb9) = 0u;
    GP4_GLOBAL(uint8_t, 0x0088fbba) = 0u;
    if ((GP4_FIELD(uint32_t, rec, 0) & 0x10u) != 0u) {
        GP4_GLOBAL(uint32_t, 0x0088fbcc) = 0u;
        GP4_GLOBAL(uint32_t, 0x0088fbd0) = 0u;
        GP4_GLOBAL(uint32_t, 0x0088fbd4) = 0u;
        GP4_GLOBAL(uint32_t, 0x0088fbd8) = 0u;
        GP4_GLOBAL(uint32_t, 0x0088fbe4) = 0xa000u;
        GP4_GLOBAL(uint32_t, 0x0088fbe8) = 0xa000u;
        SumWheels(c, rec, 0x48u, GP4_GLOBAL(uint32_t, 0x0088fc6c));

        c.eax = GP4_GLOBAL(uint32_t, 0x0088fbcc) | GP4_GLOBAL(uint32_t, 0x0088fbd0);
        if (c.eax != 0u) {
            GP4_GLOBAL(uint8_t, 0x0088fbb9) = 0xffu;
            const uint32_t ratio =
                Ratio(c, GP4_GLOBAL(uint32_t, 0x0088fbcc) + GP4_GLOBAL(uint32_t, 0x0088fbd0),
                      GP4_GLOBAL(uint32_t, 0x0088fbd0));
            GP4_GLOBAL(uint32_t, 0x0088fbe4) = ratio << 8;
            uint32_t level = MulShr14(c.ecx >> 1, GP4_GLOBAL(uint32_t, 0x0088f6ec), &high);
            c.edx = high;
            level = ClampRange(level, 0x4000);
            GP4_GLOBAL(uint32_t, 0x0088fbdc) = level;
            c.eax = level;
        }
        c.eax = GP4_GLOBAL(uint32_t, 0x0088fbd4) | GP4_GLOBAL(uint32_t, 0x0088fbd8);
        if (c.eax != 0u) {
            GP4_GLOBAL(uint8_t, 0x0088fbba) = 0xffu;
            const uint32_t ratio =
                Ratio(c, GP4_GLOBAL(uint32_t, 0x0088fbd4) + GP4_GLOBAL(uint32_t, 0x0088fbd8),
                      GP4_GLOBAL(uint32_t, 0x0088fbd8));
            GP4_GLOBAL(uint32_t, 0x0088fbe8) = ratio << 8;
            uint32_t level = MulShr14(c.ecx >> 1, GP4_GLOBAL(uint32_t, 0x0088f6ec), &high);
            c.edx = high;
            level = ClampRange(level, 0x4000);
            GP4_GLOBAL(uint32_t, 0x0088fbe0) = level;
            c.eax = level;
        }
    }
    Trigger(c, 7u, GP4_GLOBAL(uint8_t, 0x0088fbb9), GP4_GLOBAL(uint32_t, 0x0088fbdc), 0x100000u,
            GP4_GLOBAL(uint32_t, 0x0088fbe4));
    Trigger(c, 0x1eu, GP4_GLOBAL(uint8_t, 0x0088fbba), GP4_GLOBAL(uint32_t, 0x0088fbe0), 0x100000u,
            GP4_GLOBAL(uint32_t, 0x0088fbe8));

    // samples 8 and 0x1f
    GP4_GLOBAL(uint8_t, 0x0088fbbb) = 0u;
    GP4_GLOBAL(uint8_t, 0x0088fbbc) = 0u;
    if ((GP4_FIELD(uint32_t, rec, 0) & 0x20u) != 0u) {
        GP4_GLOBAL(uint32_t, 0x0088fbcc) = 0u;
        GP4_GLOBAL(uint32_t, 0x0088fbd0) = 0u;
        GP4_GLOBAL(uint32_t, 0x0088fbd4) = 0u;
        GP4_GLOBAL(uint32_t, 0x0088fbd8) = 0u;
        SumWheels(c, rec, 0x58u, GP4_GLOBAL(uint32_t, 0x0088fc70));

        c.edx = GP4_GLOBAL(uint32_t, 0x0088fbcc) | GP4_GLOBAL(uint32_t, 0x0088fbd0);
        if (c.edx != 0u) {
            GP4_GLOBAL(uint8_t, 0x0088fbbb) = 0xffu;
            uint32_t level = (GP4_GLOBAL(uint32_t, 0x0088fbcc) + GP4_GLOBAL(uint32_t, 0x0088fbd0)) >> 2;
            level = MulShr14(level, GP4_GLOBAL(uint32_t, 0x0088f6ec), &high);
            level = MulShr14(level, GP4_GLOBAL(uint32_t, 0x0088fc2c), &high);
            c.edx = high;
            level = ClampRange(level, 0x4000);
            GP4_GLOBAL(uint32_t, 0x0088fbdc) = level;
            c.eax = level;
        }
        c.edx = GP4_GLOBAL(uint32_t, 0x0088fbd4) | GP4_GLOBAL(uint32_t, 0x0088fbd8);
        if (c.edx != 0u) {
            GP4_GLOBAL(uint8_t, 0x0088fbbc) = 0xffu;
            uint32_t level = (GP4_GLOBAL(uint32_t, 0x0088fbd4) + GP4_GLOBAL(uint32_t, 0x0088fbd8)) >> 2;
            level = MulShr14(level, GP4_GLOBAL(uint32_t, 0x0088f6ec), &high);
            level = MulShr14(level, GP4_GLOBAL(uint32_t, 0x0088fc2c), &high);
            c.edx = high;
            level = ClampRange(level, 0x4000);
            GP4_GLOBAL(uint32_t, 0x0088fbe0) = level;
            c.eax = level;
        }
    }
    c.edx = GP4_GLOBAL(uint32_t, 0x0088fc60);
    Trigger(c, 8u, GP4_GLOBAL(uint8_t, 0x0088fbbb), GP4_GLOBAL(uint32_t, 0x0088fbdc), c.edx, 0xa000u);
    c.edx = GP4_GLOBAL(uint32_t, 0x0088fc64);
    Trigger(c, 0x1fu, GP4_GLOBAL(uint8_t, 0x0088fbbc), GP4_GLOBAL(uint32_t, 0x0088fbe0), c.edx, 0xa000u);

    gp4::call_regs(0x0051a989, c);
    gp4::call_regs(0x0051ace6, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00519d72, FUN_00519d72, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (cf, pf, af, zf, sf, of); globals=layout=carbg_0066fef0+full_00518b09+chan_005188f5+chan_00518654+snd_00518758+player_0040f8d9+state_00418d27+sndsel_00518545+sndrec_0051a78d+snd_0051ace6+sndgate_0051a78d; gfields={0x0066d7a4:u8{0x80,0,0,1}, 0x00625af4*22/0xa8:i32{=262144,262144,262144,196608,-32768,0,4096}, 0x00625af8*22/0xa8:i32{=262144,262144,262144,196608,-32768,0,4096}, 0x00625afc*22/0xa8:i32{=262144,262144,262144,196608,-32768,0,4096}, 0x00625b00*22/0xa8:i32{=262144,262144,262144,196608,-32768,0,4096}, 0x0088f6f0:u32{=16384,16384,8192,0,1000}, 0x00625ac4*22/0xa8:u32{=0x7fffff,0x7fffff,0x20000,0x1000,5,0x12345}}")
