#include <gp4/gp4.h>
#include <gp4/flags.h>

// Signed 64-bit product of a one-operand `imul`: edx gets the high dword; the low dword of the
// product shifted right by n (`shrd eax, edx, n`) is returned.
static inline uint32_t ImulShrd(gp4::Regs& c, uint32_t a, uint32_t b, unsigned n) {
    const int64_t product = static_cast<int64_t>(static_cast<int32_t>(a)) * static_cast<int32_t>(b);
    c.edx = static_cast<uint32_t>(static_cast<uint64_t>(product) >> 32);
    return static_cast<uint32_t>(static_cast<uint64_t>(product) >> n);
}

// Sample `index` ([0x88f6cc]) while sound runs ([0x852d6a] == 0): when its control byte *ctl is
// set, or else bit 7 of its flag byte [0x88fb28 + index] is, and the sample is loaded (0x51f27f
// CF): [0x88fbac] = keep, start mode [0x88f6e0] = *ctl and, for mode 0xff, the ramp targets
// [0x88f6d0] = 2 * level (*level, or edx when null), [0x88f6d4] = *target (ecx when null),
// [0x88f6d8] = [0x88fc74] (0xa000 unless byte [0x7ab185] is 0xff); then 0x51f263. eax is
// pushed/popped around the block. Out of line so the sample index stays a register operand.
static __declspec(noinline) void Sample(gp4::Regs& c, uint32_t index, const uint8_t* ctl, uint32_t keep,
                                        const uint32_t* level, const uint32_t* target) {
    const uint32_t saved = c.eax;
    const uint8_t paused = GP4_GLOBAL(uint8_t, 0x00852d6a);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(paused));
    if (paused == 0u) {
        c.eax = index;
        GP4_GLOBAL(uint32_t, 0x0088f6cc) = index;
        const uint8_t force = *ctl;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(force, 0u));
        bool go = force != 0u;
        if (!go) {
            const uint8_t bit = static_cast<uint8_t>(GP4_ARRAY(uint8_t, 0x0088fb28)[index] & 0x80u);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(bit));
            go = bit != 0u;
        }
        if (go) {
            gp4::call_regs(0x0051f27f, c);
            if ((c.eflags & gp4::CF) != 0u) {
                GP4_GLOBAL(uint32_t, 0x0088fbac) = keep;
                const uint8_t mode = *ctl;
                c.eax = (c.eax & 0xffffff00u) | mode;
                GP4_GLOBAL(uint8_t, 0x0088f6e0) = mode;
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
                if (mode == 0xffu) {
                    const uint32_t lv = (level != nullptr) ? *level : c.edx;
                    GP4_GLOBAL(uint32_t, 0x0088f6d0) = lv << 1;
                    const uint32_t tg = (target != nullptr) ? *target : c.ecx;
                    GP4_GLOBAL(uint32_t, 0x0088f6d4) = tg;
                    uint32_t ramp = GP4_GLOBAL(uint32_t, 0x0088fc74);
                    const uint8_t sel = GP4_GLOBAL(uint8_t, 0x007ab185);
                    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(sel, 0xffu));
                    if (sel != 0xffu) {
                        ramp = 0xa000u;
                    }
                    c.eax = ramp;
                    GP4_GLOBAL(uint32_t, 0x0088f6d8) = ramp;
                }
                gp4::call_regs(0x0051f263, c);
            }
        }
    }
    c.eax = saved;
}

// The listener update for the car esi: its snapshot record (0x418901) becomes ebx, then the
// position/pan terms (0x518f17) and the engine trigger (0x519bb2).
static inline void Listen(gp4::Regs& c) {
    gp4::call_regs(0x00418901, c);
    c.ebx = c.eax;
    gp4::call_regs(0x00518f17, c);
    gp4::call_regs(0x00519bb2, c);
}

static inline void ResetScales() {
    GP4_GLOBAL(uint32_t, 0x0088fce4) = 0x4000u;
    GP4_GLOBAL(uint32_t, 0x0088fce8) = 0x4000u;
    GP4_GLOBAL(uint32_t, 0x0088fc74) = 0xa000u;
}

static inline uint32_t Clamp4000(uint32_t v) {
    if (static_cast<int32_t>(v) < 0) {
        v = 0u;
    }
    if (static_cast<int32_t>(v) > 0x4000) {
        v = 0x4000u;
    }
    return v;
}

// FUNCTION: GP4 0x0051935b
// pushal/popal routine (every register comes back unchanged; the flags are those of the last
// writer). Unless sound is paused ([0x852d6a]) it runs 0x51915c, the listener updates for the
// viewed car [0x679d30] (and, in mode [0x66d7a4] == 0x80, the previous car [0x88fb98]; else,
// with bit 3 of its record dword +4, the next car of the order walk 0x418f8f), the level step
// 0x518e26, then derives the engine pitches 0x88fc04/08/0c and volumes 0x88fc10/14/84 from the
// snapshot record (+4 flags, +8, +0x90, +0x94) and fires the samples 0/1 (or 0x21/0x22 in mode
// 0x80), 0x3b, 6/0x23 and the rotating sample 2..4 (0x17..0x19).
void __cdecl FUN_0051935b(gp4::Regs* r) {
    const uint8_t paused = GP4_GLOBAL(uint8_t, 0x00852d6a);
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(paused));
    if (paused != 0u) {
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    gp4::call_regs(0x0051915c, c);
    ResetScales();
    c.esi = GP4_GLOBAL(uint32_t, 0x00679d30);
    gp4::call_regs(0x00418901, c);
    c.ebx = c.eax;

    const uint8_t mode = GP4_GLOBAL(uint8_t, 0x0066d7a4);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0x80u));
    if (mode != 0x80u) {
        const uint32_t ahead = GP4_FIELD(uint32_t, c.ebx, 4) & 8u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(ahead));
        if (ahead != 0u) {
            gp4::call_regs(0x00418f8f, c);
            if ((c.eflags & gp4::CF) == 0u) {
                c.esi = c.eax;
                Listen(c);
            }
            ResetScales();
            c.esi = GP4_GLOBAL(uint32_t, 0x00679d30);
        }
    } else {
        c.esi = GP4_GLOBAL(uint32_t, 0x0088fb98);
        const uint32_t viewed = GP4_GLOBAL(uint32_t, 0x00679d30);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.esi, viewed));
        if (c.esi != viewed) {
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.esi));
            if (c.esi != 0u) {
                Listen(c);
            }
        }
        c.esi = GP4_GLOBAL(uint32_t, 0x00679d30);
        Listen(c);
    }

    gp4::call_regs(0x00418901, c);
    c.ebx = c.eax;
    gp4::call_regs(0x00518e26, c);
    uint8_t* rec = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(c.ebx));

    uint8_t& onA = GP4_GLOBAL(uint8_t, 0x0088fbbf);
    uint8_t& onB = GP4_GLOBAL(uint8_t, 0x0088fbc0);
    uint8_t& onC = GP4_GLOBAL(uint8_t, 0x0088fbc1);
    uint8_t& onRot = GP4_GLOBAL(uint8_t, 0x0088fbbd);
    uint8_t& onX = GP4_GLOBAL(uint8_t, 0x0088fbc2);
    onA = 0u;
    onB = 0u;
    onC = 0u;
    onRot = 0u;
    onX = 0u;

    const uint32_t b2 = GP4_FIELD(uint32_t, rec, 4) & 2u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(b2));
    bool running = b2 != 0u;
    if (!running) {
        const uint32_t b4 = GP4_FIELD(uint32_t, rec, 4) & 4u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(b4));
        running = b4 != 0u;
    }
    if (running) {
        onA = 0xffu;
        onB = 0xffu;
        onC = 0xffu;
        uint32_t rpm = GP4_FIELD(uint32_t, rec, 0x94);
        if (static_cast<int32_t>(rpm) > 0x4650) {
            rpm = 0x4650u;
        }
        if (static_cast<int32_t>(rpm) < 0x1f4) {
            rpm = 0x1f4u;
        }
        c.ecx = rpm;
        gp4::call_regs(0x00418fca, c);
        uint32_t delta = c.ecx - c.eax;
        if (static_cast<int32_t>(delta) < 0) {
            delta = 0u - delta;
        }
        if (static_cast<int32_t>(delta) > 0x400) {
            delta = 0x400u;
        }
        delta <<= 4;
        c.ebp = delta;
        uint32_t floor = delta;
        if (static_cast<int32_t>(floor) < GP4_GLOBAL(int32_t, 0x0088fbf8)) {
            floor = GP4_GLOBAL(uint32_t, 0x0088fbf8);
        }
        GP4_GLOBAL(uint32_t, 0x0088fc34) = floor;

        uint32_t p = ImulShrd(c, rpm, GP4_GLOBAL(uint32_t, 0x0088fd14), 6);
        GP4_GLOBAL(uint32_t, 0x0088fc04) = ImulShrd(c, p, GP4_GLOBAL(uint32_t, 0x0088fce4), 14);
        p = ImulShrd(c, rpm, GP4_GLOBAL(uint32_t, 0x0088fd18), 6);
        GP4_GLOBAL(uint32_t, 0x0088fc08) = ImulShrd(c, p, GP4_GLOBAL(uint32_t, 0x0088fce4), 14);
        p = ImulShrd(c, rpm, GP4_GLOBAL(uint32_t, 0x0088fd1c), 6);
        p = ImulShrd(c, p, GP4_GLOBAL(uint32_t, 0x0088fce4), 14);
        GP4_GLOBAL(uint32_t, 0x0088fc0c) = p;

        uint32_t load = GP4_FIELD(uint32_t, rec, 0x90);
        if (static_cast<int32_t>(load) > 0x400) {
            load = 0x400u;
        }
        load <<= 4;
        c.ecx = load;
        uint32_t v = ImulShrd(c, load, GP4_GLOBAL(uint32_t, 0x0088f6e8), 14);
        v = ImulShrd(c, v, GP4_GLOBAL(uint32_t, 0x0088fc34), 14);
        v = ImulShrd(c, v, GP4_GLOBAL(uint32_t, 0x0088fce8), 14);
        GP4_GLOBAL(uint32_t, 0x0088fc10) = ImulShrd(c, v, GP4_GLOBAL(uint32_t, 0x0088fbec), 14);
        GP4_GLOBAL(uint32_t, 0x0088fc84) = v;

        uint32_t w = 0x4000u - load;
        if (static_cast<int32_t>(w) < GP4_GLOBAL(int32_t, 0x0088fbf0)) {
            w = GP4_GLOBAL(uint32_t, 0x0088fbf0);
        }
        w = ImulShrd(c, w, GP4_GLOBAL(uint32_t, 0x0088f6e8), 14);
        w = ImulShrd(c, w, GP4_GLOBAL(uint32_t, 0x0088fc34), 14);
        w = ImulShrd(c, w, GP4_GLOBAL(uint32_t, 0x0088fce8), 14);
        GP4_GLOBAL(uint32_t, 0x0088fc14) = w;
        c.eax = w;

        onX = 0u;
        if (GP4_GLOBAL(uint8_t, 0x007c2ea9) != 0u && (GP4_FIELD(uint32_t, rec, 4) & 0x10u) != 0u) {
            const uint32_t span = GP4_GLOBAL(uint32_t, 0x0088fc94);
            uint32_t s = (GP4_FIELD(uint32_t, rec, 8) >> 8) - 0x1280u + span;
            c.eax = s;
            if (static_cast<int32_t>(s) >= 0) {
                onX = 0xffu;
                if (static_cast<int32_t>(s) > GP4_GLOBAL(int32_t, 0x0088fc94)) {
                    s = GP4_GLOBAL(uint32_t, 0x0088fc94);
                }
                const int64_t num = static_cast<int64_t>(static_cast<int32_t>(s)) * GP4_GLOBAL(int32_t, 0x0088fc88);
                int32_t rem;
                const uint32_t q = static_cast<uint32_t>(gp4::idiv64(num, GP4_GLOBAL(int32_t, 0x0088fc94), &rem));
                c.edx = static_cast<uint32_t>(rem);
                const uint32_t g = Clamp4000(ImulShrd(c, q, GP4_GLOBAL(uint32_t, 0x0088fc84), 14));
                GP4_GLOBAL(uint32_t, 0x0088fc84) = ImulShrd(c, g, GP4_GLOBAL(uint32_t, 0x0088fc90), 14);
                uint32_t h = ImulShrd(c, g, GP4_GLOBAL(uint32_t, 0x0088fc8c), 14);
                h = 0x4000u - h;
                h = Clamp4000(ImulShrd(c, h, GP4_GLOBAL(uint32_t, 0x0088fc10), 14));
                GP4_GLOBAL(uint32_t, 0x0088fc10) = h;
                c.eax = h;
            }
        }
    }

    if ((GP4_FIELD(uint32_t, rec, 4) & 2u) == 0u) {
        onX = 0u;
        onA = 0u;
        onC = 0u;
        onRot = 0u;
        if ((GP4_FIELD(uint32_t, rec, 4) & 4u) != 0u) {
            uint32_t m = GP4_GLOBAL(uint32_t, 0x0088fc10);
            if (static_cast<int32_t>(m) < GP4_GLOBAL(int32_t, 0x0088fc14)) {
                m = GP4_GLOBAL(uint32_t, 0x0088fc14);
            }
            m = ImulShrd(c, m, GP4_GLOBAL(uint32_t, 0x0088fbfc), 14);
            GP4_GLOBAL(uint32_t, 0x0088fc10) = m;
            GP4_GLOBAL(uint32_t, 0x0088fc14) = m;
            GP4_GLOBAL(uint32_t, 0x0088fc84) = m;
            c.eax = m;
        } else {
            onB = 0u;
        }
    }

    uint8_t& ctl0 = GP4_GLOBAL(uint8_t, 0x0088fbc3);
    uint8_t& ctl1 = GP4_GLOBAL(uint8_t, 0x0088fbc4);
    uint8_t& ctl6 = GP4_GLOBAL(uint8_t, 0x0088fbc5);
    uint8_t& ctl21 = GP4_GLOBAL(uint8_t, 0x0088fbc6);
    uint8_t& ctl22 = GP4_GLOBAL(uint8_t, 0x0088fbc7);
    uint8_t& ctl23 = GP4_GLOBAL(uint8_t, 0x0088fbc8);
    if (GP4_GLOBAL(uint8_t, 0x0066d7a4) != 0x80u) {
        ctl0 = onA;
        ctl1 = onB;
        ctl6 = onC;
        ctl21 = 0u;
        ctl22 = 0u;
        ctl23 = 0u;
    } else {
        ctl21 = onA;
        ctl22 = onB;
        ctl23 = onC;
        ctl0 = 0u;
        ctl1 = 0u;
        ctl6 = 0u;
    }
    c.eax = (c.eax & 0xffffff00u) | onC;

    const uint32_t* const volA = &GP4_GLOBAL(uint32_t, 0x0088fc10);
    const uint32_t* const volB = &GP4_GLOBAL(uint32_t, 0x0088fc14);
    const uint32_t* const pitchA = &GP4_GLOBAL(uint32_t, 0x0088fc04);
    const uint32_t* const pitchB = &GP4_GLOBAL(uint32_t, 0x0088fc08);
    const uint32_t* const pitchC = &GP4_GLOBAL(uint32_t, 0x0088fc0c);
    Sample(c, 0x00u, &ctl0, 0xffffffffu, volA, pitchA);
    Sample(c, 0x01u, &ctl1, 0xffffffffu, volB, pitchB);
    Sample(c, 0x21u, &ctl21, 0xffffffffu, volA, pitchA);
    Sample(c, 0x22u, &ctl22, 0xffffffffu, volB, pitchB);
    Sample(c, 0x3bu, &onX, 0xffffffffu, &GP4_GLOBAL(uint32_t, 0x0088fc84), pitchA);

    uint32_t idle = ImulShrd(c, 0x4000u - c.ebp, GP4_GLOBAL(uint32_t, 0x0088fbf4), 14);
    idle = ImulShrd(c, idle, GP4_GLOBAL(uint32_t, 0x0088f6e8), 14);
    idle = ImulShrd(c, idle, GP4_GLOBAL(uint32_t, 0x0088fce8), 14);
    c.eax = idle;
    c.edx = idle;
    if (idle == 0u) {
        onC = 0u;
    }
    Sample(c, 0x06u, &ctl6, 0xffffffffu, nullptr, pitchC);
    Sample(c, 0x23u, &ctl23, 0xffffffffu, nullptr, pitchC);

    const uint32_t b20 = GP4_FIELD(uint32_t, rec, 4) & 0x20u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(b20));
    if (b20 != 0u) {
        const uint32_t b2b = GP4_FIELD(uint32_t, rec, 4) & 2u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(b2b));
        if (b2b != 0u) {
            onRot = 0xffu;
            int32_t slot = GP4_GLOBAL(int32_t, 0x0088fc3c) + 1;
            if (slot > 2) {
                slot = 0;
            }
            GP4_GLOBAL(int32_t, 0x0088fc3c) = slot;
            c.edi = static_cast<uint32_t>(slot);
            const uint32_t pitch = ImulShrd(c, GP4_ARRAY(uint32_t, 0x0088fc40)[slot],
                                            GP4_ARRAY(uint32_t, 0x0088fc50)[slot], 14);
            c.ecx = pitch << 8;
            if (GP4_GLOBAL(uint8_t, 0x0066d7a4) != 0x80u) {
                c.edi += 2u;
            } else {
                c.edi += 0x17u;
            }
            uint32_t vol = ImulShrd(c, GP4_GLOBAL(uint32_t, 0x0088fc24), GP4_GLOBAL(uint32_t, 0x0088f6e8), 14);
            vol = ImulShrd(c, vol, GP4_GLOBAL(uint32_t, 0x0088fce8), 14);
            c.eax = vol;
            c.edx = vol;
            Sample(c, c.edi, &onRot, 0u, nullptr, nullptr);
        }
    }

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0051935b, FUN_0051935b, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (cf, pf, af, zf, sf, of); globals=layout=carbg_0066fef0+list_0066fe3c+full_00518b09+chan_005188f5+chan_00518654+snd_00518758+state_00418d27+order_00418f8f+player_0040f8d9+sndsel_00518545+sndrec_0051a78d+snd_0051ace6+cam_00518f17+eng_00519bb2+sndgate_0051a78d; gfields={0x0066d7a4:u8{=0x80,0x80,0,1,0xff}, 0x00679d30:u32{=0x66fef0,0x67030c,0x670728}, 0x0088fb98:u32{=0,0x66fef0,0x67030c,0x670728}, 0x00625ac4*22/0xa8:u32{=0x100000,0x110000,0x118000,0x120000,0x124000,0x127f00,0x128000,0x128100,0x140000,0x7fffff,0,0x10ff,0x20000}, 0x0088fc94:u32{=0x400,0x800,0x1000,0x1280,0x2000}, 0x0088fc88:i32{=0x10000,0x10000,-0x4000,-0x4000,0x4000,0x8000,0}, 0x0088fc8c:i32{=0x4000,0x8000,-0x4000,-0x40000,0x40000,0x1000}, 0x00625ac0*22/0xa8:u32{0x12,0x16,0x32,0x36,0x3e,0x1a,0x04,0x24,0x2e,0x0}, 0x007c2ea9:u8{=1,1,0x80,0}, 0x0088fc90:i32{=0x4000,0x2000,0x8000,-0x2000}}")
