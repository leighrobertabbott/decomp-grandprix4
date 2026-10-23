#include <gp4/gp4.h>
#include <gp4/flags.h>

// One helper per call target so the compiler keeps distinct call sites.
static __declspec(noinline) void CallSampleLoaded(gp4::Regs& c) {
    gp4::call_regs(0x0051f27f, c);
}
static __declspec(noinline) void CallSampleStart(gp4::Regs& c) {
    gp4::call_regs(0x0051f263, c);
}

// |x| as the original's `test eax,-1; jns; neg eax` (0x80000000 stays 0x80000000).
static inline uint32_t Magnitude(uint32_t x) {
    return (static_cast<int32_t>(x) < 0) ? (0u - x) : x;
}

// `shr eax,5; imul dword [0x88f6f0]; shrd eax,edx,0xe; cmp eax,0x4000; jle; mov eax,0x4000`.
static inline uint32_t ScaleLevel(uint32_t magnitude) {
    const int64_t product = static_cast<int64_t>(static_cast<int32_t>(magnitude >> 5)) *
                            GP4_GLOBAL(int32_t, 0x0088f6f0);
    int32_t level = static_cast<int32_t>(static_cast<uint32_t>(static_cast<uint64_t>(product) >> 14));
    if (level > 0x4000) {
        level = 0x4000;
    }
    return static_cast<uint32_t>(level);
}

// First-part trigger of sample `sample` with level `level` (record still in ebx): when unmuted
// ([0x852d6a] zero) the sample goes to [0x88f6cc]; `mov al,0xff; cmp al,0` always takes the jne to
// the loaded test 0x51f27f (CF); loaded: [0x88fbac] = 0, [0x88f6e0] = 0xff, [0x88f6d0] = level * 2,
// [0x88f6d4] = 0x100000, [0x88f6d8] = 0xa000 (both arms of the [0x7ab185] compare) and 0x51f263.
static __declspec(noinline) void TriggerRecordSample(gp4::Regs& c, uint32_t sample, uint32_t level) {
    const uint32_t muted = GP4_GLOBAL(uint8_t, 0x00852d6a);
    if (muted != 0u) {
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(muted));
        return;
    }
    GP4_GLOBAL(uint32_t, 0x0088f6cc) = sample;
    c.eax = sample;
    c.edx = level;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(0xffu, 0u));
    CallSampleLoaded(c);
    if ((c.eflags & gp4::flags::CF) == 0u) {
        return;
    }
    GP4_GLOBAL(uint32_t, 0x0088fbac) = 0u;
    GP4_GLOBAL(uint8_t, 0x0088f6e0) = 0xffu;
    GP4_GLOBAL(uint32_t, 0x0088f6d0) = level << 1;
    GP4_GLOBAL(uint32_t, 0x0088f6d4) = 0x100000u;
    c.eax = 0xa000u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(GP4_GLOBAL(uint8_t, 0x007ab185), 0xffu));
    GP4_GLOBAL(uint32_t, 0x0088f6d8) = 0xa000u;
    CallSampleStart(c);
}

// Sound trigger pair driven by the per-car sound snapshot in ebx (called by 0x519d72 before 0x51ace6).
// Part 1, bit 0x40 of [ebx]: |[ebx+0x98]| at or above the threshold [0x88fd34] sets [0x88fbb8] = 0xff and
// scales it ((|x| >> 5) * [0x88f6f0] >> 14, clamped to 0x4000); samples 0xa and 9 are then started at that
// level. Part 2, bit 0x80 of [ebx]: [0x88fbb8] = 0xff; [ebx+0x9c] zero returns 0, |[ebx+0x9c]| below
// [0x88fd38] returns |x|, otherwise the scaled level. Sample 0xe is then tested when unmuted and either
// part 2 armed it ([0x88fbb8] = 0xff) or its flag byte [0x88fb36] has bit 0x80; loaded:
// [0x88fbac] = -1, [0x88f6e0] = [0x88fbb8], and when that is 0xff [0x88f6d0] = level * 2,
// [0x88f6d4] = 0xa8000, [0x88f6d8] = 0xa000; then 0x51f263 (with ebx = 0xa8000). eax returns the last
// level/magnitude (or the entry eax when neither bit is set), edx the part-2 level (else 0), ebx is kept.
// FUNCTION: GP4 0x0051a989
void __cdecl FUN_0051a989(gp4::Regs* r) {
    const uint32_t record = r->ebx;
    const uint32_t control = GP4_FIELD(uint32_t, record, 0);

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    uint32_t eax = r->eax;
    uint32_t edx = 0u;
    GP4_GLOBAL(uint8_t, 0x0088fbb8) = 0u;
    if ((control & 0x40u) != 0u) {
        eax = Magnitude(GP4_FIELD(uint32_t, record, 0x98));
        if (static_cast<int32_t>(eax) >= GP4_GLOBAL(int32_t, 0x0088fd34)) {
            GP4_GLOBAL(uint8_t, 0x0088fbb8) = 0xffu;
            eax = ScaleLevel(eax);
            c.ebx = record;
            TriggerRecordSample(c, 0xau, eax);
            TriggerRecordSample(c, 9u, eax);
        }
    }

    edx = 0u;
    GP4_GLOBAL(uint8_t, 0x0088fbb8) = 0u;
    if ((control & 0x80u) != 0u) {
        GP4_GLOBAL(uint8_t, 0x0088fbb8) = 0xffu;
        const uint32_t value = GP4_FIELD(uint32_t, record, 0x9c);
        if (value == 0u) {
            r->eax = 0u;
            r->edx = 0u;
            r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic32(0u));
            return;
        }
        const uint32_t magnitude = Magnitude(value);
        const int32_t threshold = GP4_GLOBAL(int32_t, 0x0088fd38);
        if (static_cast<int32_t>(magnitude) < threshold) {
            r->eax = magnitude;
            r->edx = 0u;
            r->eflags = gp4::flags::merge(
                r->eflags, gp4::flags::sub32(magnitude, static_cast<uint32_t>(threshold)));
            return;
        }
        eax = ScaleLevel(magnitude);
        edx = eax;
    }

    r->eax = eax;
    r->edx = edx;

    const uint32_t muted = GP4_GLOBAL(uint8_t, 0x00852d6a);
    if (muted != 0u) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(muted));
        return;
    }
    GP4_GLOBAL(uint32_t, 0x0088f6cc) = 0xeu;

    const uint32_t mode = GP4_GLOBAL(uint8_t, 0x0088fbb8);
    uint32_t flags = gp4::flags::sub8(mode, 0u);
    if (mode == 0u) {
        const uint32_t armed = GP4_GLOBAL(uint8_t, 0x0088fb36) & 0x80u;
        flags = gp4::flags::logic8(armed);
        if (armed == 0u) {
            r->eflags = gp4::flags::merge(r->eflags, flags);
            return;
        }
    }

    c.eax = 0xeu;
    c.ebx = 0xa8000u;
    c.edx = edx;
    c.eflags = gp4::flags::merge(c.eflags, flags);
    CallSampleLoaded(c);
    if ((c.eflags & gp4::flags::CF) == 0u) {
        r->eflags = gp4::flags::merge(r->eflags, c.eflags);
        return;
    }

    GP4_GLOBAL(uint32_t, 0x0088fbac) = 0xffffffffu;
    GP4_GLOBAL(uint8_t, 0x0088f6e0) = static_cast<uint8_t>(mode);
    c.eax = mode;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
    if (mode == 0xffu) {
        GP4_GLOBAL(uint32_t, 0x0088f6d0) = edx << 1;
        GP4_GLOBAL(uint32_t, 0x0088f6d4) = 0xa8000u;
        c.eax = 0xa000u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(GP4_GLOBAL(uint8_t, 0x007ab185), 0xffu));
        GP4_GLOBAL(uint32_t, 0x0088f6d8) = 0xa000u;
    }
    CallSampleStart(c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0051a989, FUN_0051a989, "regs(eax:u32, ebx:ptr[0xa8]:{*bytes, 0:u32{0x40,0x80,0xc0,0,0xffffffff}, 0x98:i32{0,1,-1,0x7fffffff,-2147483648,1048576,-1048576,65536}, 0x9c:i32{0,0,1,-1,-2147483648,1048576,-1048576,65536}}) -> (eax, edx, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=full_00518b09+chan_005188f5+chan_00518654+snd_00518758+snd_0051ace6+sndsel_00518545; gfields={0x00852d6a:u8{0,0,0,0x80}}")
