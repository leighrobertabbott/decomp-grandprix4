#include <gp4/gp4.h>
#include <gp4/flags.h>

// Starts a sample on a free channel (called from the sample-start entry 0x00518758 with eax = sample index).
// The sample record is 0x1c bytes at 0x00b1c8e8 + index * 0x1c; its address is remembered in [0x0088fbb0].
// A record whose first dword is zero is not loaded: CF set, eax = record address, flags of the `cmp`.
// Otherwise a channel is claimed in the 16-byte table 0x0088f988 by 0x00518b09 (eax = -1 and CF set when
// all are in use). The channel is then set up through the sound hooks 0x00518bff / 0x00518c83 / 0x00518cfe
// with the pushes and pops of the original restoring ecx/ebx/ebp/eax around them. The record flags dword
// (+0x14) bit 0 is forced by [0x0088fbac] (1: keep, 0: clear, otherwise set); when it is set the channel
// byte becomes 0x81 (looping). The back-end stub 0x0050a050 gets (index, flags) and the routine returns the
// channel in eax with CF clear; the other flags are those of `test ecx, 1`.
// FUNCTION: GP4 0x00518b2d
void __cdecl FUN_00518b2d(gp4::Regs* r) {
    const uint32_t sample = r->eax;
    r->ebp = sample;
    uint8_t* record = GP4_ARRAY(uint8_t, 0x00b1c8e8) + sample * 0x1cu;
    GP4_GLOBAL(uint32_t, 0x0088fbb0) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(record));
    const uint32_t loaded = GP4_FIELD(uint32_t, record, 0);
    if (loaded == 0u) {
        r->eax = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(record));
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(loaded, 0u) | static_cast<uint32_t>(gp4::flags::CF));
        return;
    }

    gp4::call_regs(0x00518b09, *r);
    const uint32_t channel = r->eax;
    if (channel == 0xffffffffu) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(channel, 0xffffffffu) | static_cast<uint32_t>(gp4::flags::CF));
        return;
    }

    const uint32_t savedEcx = r->ecx;
    const uint32_t savedEbp = r->ebp;
    const uint32_t savedEbx = r->ebx;
    gp4::call_regs(0x00518bff, *r);
    r->edx = savedEcx;
    r->ebp = savedEbp;
    r->eax = channel;
    gp4::call_regs(0x00518c83, *r);
    r->ebx = savedEbx;
    r->eax = channel;
    gp4::call_regs(0x00518cfe, *r);

    const uint32_t current = GP4_GLOBAL(uint32_t, 0x0088fbb0);
    r->edx = current;
    uint32_t flags = GP4_FIELD(uint32_t, reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(current)), 0x14);
    const uint32_t mode = GP4_GLOBAL(uint32_t, 0x0088fbac);
    if (mode != 1u) {
        if (mode == 0u) {
            flags &= 0xfffffffeu;
        } else {
            flags |= 1u;
        }
    }
    r->ecx = flags;
    r->ebp = savedEbp;
    if ((flags & 1u) != 0u) {
        GP4_ARRAY(uint8_t, 0x0088f988)[channel] = 0x81u;
    }
    gp4::stdcall_<0x0050a050, uint8_t>(savedEbp, flags);
    r->eax = channel;
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic32(flags & 1u) & ~static_cast<uint32_t>(gp4::flags::CF));
}
GP4_IMPL(0x00518b2d, FUN_00518b2d, "regs(eax:u32[0..99], ecx:u32, edx:i32[-5..0x90]) -> (eax, ecx, edx, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=full_00518b09+chan_005188f5+chan_00518654+snd_00518758")
