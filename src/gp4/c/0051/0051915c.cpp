#include <gp4/gp4.h>
#include <gp4/flags.h>

// Low dword of the signed 64-bit product a*b shifted right by 14 (imul; shrd eax,edx,0xe).
static inline uint32_t mulShr14(int32_t a, int32_t b) {
    const int64_t product = static_cast<int64_t>(a) * static_cast<int64_t>(b);
    return static_cast<uint32_t>(static_cast<uint64_t>(product) >> 14);
}

// Sample trigger tail shared by the three blocks: [0x88fbac] = keep, start mode byte
// [0x88f6e0] = mode (al), and for mode 0xff the three ramp targets 0x88f6d0/d4/d8, then the
// start/stop dispatcher 0x51f263 with the live registers.
static inline void Trigger(gp4::Regs& c, uint32_t keep, uint8_t mode) {
    GP4_GLOBAL(uint32_t, 0x0088fbac) = keep;
    c.eax = (c.eax & 0xffffff00u) | mode;
    GP4_GLOBAL(uint8_t, 0x0088f6e0) = mode;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
    if (mode == 0xffu) {
        c.eax = c.edx << 1;
        GP4_GLOBAL(uint32_t, 0x0088f6d0) = c.eax;
        c.eax = 0x100000u;
        GP4_GLOBAL(uint32_t, 0x0088f6d4) = c.eax;
        c.eax = 0xa000u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(GP4_GLOBAL(uint8_t, 0x007ab185), 0xffu));
        GP4_GLOBAL(uint32_t, 0x0088f6d8) = c.eax;
    }
    gp4::call_regs(0x0051f263, c);
}

// Sample 'index' (0x88f6cc) when enabled [0x852d6a] == 0: always when force != 0, else only when
// its flag byte [0x88fb28 + index] has bit 7 set; then 0x51f27f (CF = the sample is loaded) and
// the trigger tail.
static inline void Sample(gp4::Regs& c, uint32_t index, uint8_t force, uint32_t keep, uint8_t mode) {
    const uint32_t saved = c.eax;
    const uint8_t disabled = GP4_GLOBAL(uint8_t, 0x00852d6a);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(disabled));
    if (disabled == 0u) {
        c.eax = index;
        GP4_GLOBAL(uint32_t, 0x0088f6cc) = index;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(force, 0u));
        bool go = force != 0u;
        if (!go) {
            const uint8_t flag = GP4_ARRAY(uint8_t, 0x0088fb28)[index] & 0x80u;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(flag));
            go = flag != 0u;
        }
        if (go) {
            gp4::call_regs(0x0051f27f, c);
            if ((c.eflags & gp4::CF) != 0u) {
                Trigger(c, keep, mode);
            }
        }
    }
    c.eax = saved;
}

// FUNCTION: GP4 0x0051915c
// pushal/popal routine: every register comes back unchanged, the flags are those of the last
// writer. Unless [0x66d7a4] == 0x80, the object [0x679d30] gates two sample events: with bit 0x10
// of +0x7b, a sign change of the word difference [0x88f6b2] - [0x88f6b4] (kept in [0x88f6b0])
// fires sample 0x1a (mode 0, then mode 0xff with ramp level [0x88fc30]*[0x88f6f0] >> 14);
// finally sample 0x1c is triggered with mode 0 (bit 0x80 of +0x7a or bit 2 of +0x7b set) or
// mode 0xff with level [0x88f6f0] * 0x800 >> 14.
void __cdecl FUN_0051915c(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    bool plain = false;   // cl = 0 / edx = 0 (true) or cl = 0xff with the scaled level (false)
    const uint8_t mode_byte = GP4_GLOBAL(uint8_t, 0x0066d7a4);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode_byte, 0x80u));
    if (mode_byte != 0x80u) {
        const uint8_t* obj = GP4_GLOBAL(const uint8_t*, 0x00679d30);
        c.esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(obj));
        const uint8_t f7a = obj[0x7a] & 0x80u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(f7a));
        if (f7a != 0u) {
            plain = true;
        } else {
            const uint8_t f7b = obj[0x7b] & 0x10u;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(f7b));
            if (f7b != 0u) {
                const uint16_t diff = static_cast<uint16_t>(GP4_GLOBAL(uint16_t, 0x0088f6b2) - GP4_GLOBAL(uint16_t, 0x0088f6b4));
                const uint16_t prev = GP4_GLOBAL(uint16_t, 0x0088f6b0);
                c.edx = (c.edx & 0xffff0000u) | prev;
                GP4_GLOBAL(uint16_t, 0x0088f6b0) = diff;
                const uint16_t change = static_cast<uint16_t>(diff ^ prev);
                c.eax = (c.eax & 0xffff0000u) | change;
                c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic16(change));
                if (static_cast<int16_t>(change) < 0) {
                    Sample(c, 0x1au, 0u, 0u, 0u);
                    if (GP4_GLOBAL(uint8_t, 0x007ad868) == 0u) {
                        gp4::stdcall_<0x0050a060, void>(0x1a);
                    }
                    const uint32_t level = mulShr14(GP4_GLOBAL(int32_t, 0x0088fc30), GP4_GLOBAL(int32_t, 0x0088f6f0));
                    c.eax = level;
                    c.edx = level;
                    Sample(c, 0x1au, 0xffu, 0u, 0xffu);
                    const uint8_t enable = GP4_GLOBAL(uint8_t, 0x007ad868);
                    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(enable, 0u));
                    if (enable == 0u) {
                        gp4::stdcall_<0x0050a050, uint8_t>(0x1a, 0);
                    }
                }
            }
            const uint8_t f7b2 = obj[0x7b] & 0x02u;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(f7b2));
            plain = f7b2 != 0u;
        }
    }

    uint8_t mode;
    if (plain) {
        mode = 0u;
        c.edx = 0u;
    } else {
        mode = 0xffu;
        const uint32_t level = mulShr14(0x800, GP4_GLOBAL(int32_t, 0x0088f6f0));
        c.eax = level;
        c.edx = level;
    }
    c.ecx = (c.ecx & 0xffffff00u) | mode;
    Sample(c, 0x1cu, mode, 0xffffffffu, mode);

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0051915c, FUN_0051915c, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=full_00518b09+chan_005188f5+chan_00518654+snd_00518758+sndsel_00518545; gfields={0x00679d30:ptr[0x80]:bytes, 0x0066d7a4:u8{=0x80,0,1,0x7f}, 0x00852d6a:u8{=0,0,1,0x80}, 0x007ad868:u8{=0,0,1,0xff}, 0x007ab185:u8{=0xff,0}}")
