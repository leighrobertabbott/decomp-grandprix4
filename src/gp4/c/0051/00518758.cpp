#include <gp4/gp4.h>
#include <gp4/flags.h>

// Sample start entry (`pushal; push ds/es/fs/gs ... popal`, ends in clc / stc). Guarded by the re-entry lock byte
// [0x0095405c]: when it is already 0xff the routine returns at once with CF set. Otherwise the lock is taken, the
// start request is passed to 0x00518b2d with ebx, ecx, edx shifted right by 8 and eax = the sample index (0..99);
// a failure (CF set: sample not loaded or no free channel) releases the lock and returns with CF set. On success
// the channel ebx = eax is bound to the sample: bit 7 of the sample flag byte 0x0088fb28[sample] is set, the channel
// is marked in the bit string 0x0088f704 (btr) and 0x0088f700 (bts), 0x0088f948[channel] = sample,
// 0x0088f998[sample] = channel, three per-channel dwords are cleared (0x0088f888, 0x0088f908, 0x0088f8c8), the caller's
// original edx / ecx / ebx are stored in 0x0088f708 / 0x0088f788 / 0x0088f748 [channel], the current channel is kept
// in [0x0088f6fc], the lock is cleared and CF is cleared. popal restores every register; the flags are those of the
// last writer (the `or` of the sample flag byte on success, 0x00518b2d on failure, the lock compare on a busy lock)
// with CF forced.
// FUNCTION: GP4 0x00518758
void __cdecl FUN_00518758(gp4::Regs* r) {
    const uint32_t sample = r->eax;
    const uint32_t savedEbx = r->ebx;
    const uint32_t savedEcx = r->ecx;
    const uint32_t savedEdx = r->edx;

    const uint8_t lock = GP4_GLOBAL(uint8_t, 0x0095405c);
    if (lock == 0xffu) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(lock, 0xffu) | static_cast<uint32_t>(gp4::flags::CF));
        return;
    }
    GP4_GLOBAL(uint8_t, 0x0095405c) = 0xffu;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.ebx = savedEbx >> 8;
    c.ecx = savedEcx >> 8;
    c.edx = savedEdx >> 8;
    c.eflags = gp4::flags::merge(r->eflags, gp4::flags::logic32(savedEdx >> 8) | ((savedEdx >> 7) & 1u));
    gp4::call_regs(0x00518b2d, c);

    if ((c.eflags & gp4::flags::CF) != 0u) {
        GP4_GLOBAL(uint8_t, 0x0095405c) = 0u;
        r->eflags = gp4::flags::merge(r->eflags, c.eflags);
        return;
    }

    const uint32_t channel = c.eax;
    uint8_t* flagByte = &GP4_ARRAY(uint8_t, 0x0088fb28)[sample];
    const uint8_t flagged = static_cast<uint8_t>(*flagByte | 0x80u);
    *flagByte = flagged;
    const uint32_t f = gp4::flags::logic8(flagged);

    const int32_t word = static_cast<int32_t>(channel) >> 5;
    const uint32_t bit = 1u << (channel & 31u);
    GP4_ARRAY(uint32_t, 0x0088f704)[word] &= ~bit;
    GP4_ARRAY(uint32_t, 0x0088f948)[channel] = sample;
    GP4_ARRAY(uint32_t, 0x0088f998)[sample] = channel;
    GP4_ARRAY(uint32_t, 0x0088f888)[channel] = 0u;
    GP4_ARRAY(uint32_t, 0x0088f908)[channel] = 0u;
    GP4_ARRAY(uint32_t, 0x0088f8c8)[channel] = 0u;
    GP4_ARRAY(uint32_t, 0x0088f708)[channel] = savedEdx;
    GP4_ARRAY(uint32_t, 0x0088f788)[channel] = savedEcx;
    GP4_ARRAY(uint32_t, 0x0088f748)[channel] = savedEbx;
    GP4_ARRAY(uint32_t, 0x0088f700)[word] |= bit;
    GP4_GLOBAL(uint32_t, 0x0088f6fc) = channel;
    GP4_GLOBAL(uint8_t, 0x0095405c) = 0u;

    r->eflags = gp4::flags::merge(r->eflags, f & ~static_cast<uint32_t>(gp4::flags::CF));
}
GP4_IMPL(0x00518758, FUN_00518758, "regs(eax:u32[0..99], ebx:u32, ecx:u32, edx:u32) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=full_00518b09+chan_005188f5+chan_00518654+snd_00518758")
