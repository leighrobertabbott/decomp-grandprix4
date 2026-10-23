#include <gp4/gp4.h>
#include <gp4/flags.h>

// `test dword [0x66d844],-1; je` then `push eax; mov eax,[0x66d844]; neg eax; add eax,[0x66d814]; pop eax; js`:
// true when the due time [0x66d844] is set and already reached by the clock [0x66d814] (clock - due >= 0).
// `flags` receives the flags of the last instruction executed (the test, or the add).
static inline bool DueReached(uint32_t* flags) {
    const uint32_t due = GP4_GLOBAL(uint32_t, 0x0066d844);
    *flags = gp4::flags::logic32(due);
    if (due == 0u) {
        return false;
    }
    const uint32_t clock = GP4_GLOBAL(uint32_t, 0x0066d814);
    *flags = gp4::flags::add32(0u - due, clock);
    return static_cast<int32_t>(clock - due) >= 0;
}

// `push dword [0x66d814]; pop dword [0x66d844]; add dword [0x66d844], delay`: returns the add's flags.
static inline uint32_t SetDueAfter(uint32_t delay) {
    const uint32_t clock = GP4_GLOBAL(uint32_t, 0x0066d814);
    GP4_GLOBAL(uint32_t, 0x0066d844) = clock + delay;
    return gp4::flags::add32(clock, delay);
}

// Timed sequence stepped once per call while the byte [0x7c2ea9] has its sign bit set; the step is the
// byte [0x66d88c] (0: idle; any value above 6 resets it to 0) and [0x66d844] is the due time of the next
// step, compared with the clock [0x66d814]:
//   1: [0x66d88d] = 0 and 0x51efa6 refreshes the light words; when due, 0x518d5a, due = clock + 2000, step 2.
//   2: when due, 0x518dfd, due = clock + 8000, 0x4436b3 (random car delays), [0x63b834] = due + 4000, step 3.
//   3: 0x4436f9; when due, due = clock + 1000, [0x66d88d] = 1, 0x51efa6, step 4.
//   4: when due, [0x66d88d] + 1 (signed clamp to 5), 0x51efa6; at 5 due = clock + [0x679b1c] and step 5,
//      else due = clock + 1000.
//   5: 0x443648; when due, [0x66d88d] = 0, 0x51efa6, [0x66d838] = clock, 0x443742, due = clock + 1500, step 6.
//   6: 0x4435a5; when due, 0x443565 and step 0.
// cl holds the step byte; eax/edx/esi come back from the callees (eax = due + 4000 after step 2, the new
// count in al or [0x679b1c] after step 4); the flags are those of the last flag writer on the path taken.
// FUNCTION: GP4 0x00443abb
void __cdecl FUN_00443abb(gp4::Regs* r) {
    const uint8_t armed = GP4_GLOBAL(uint8_t, 0x007c2ea9);
    if (static_cast<int8_t>(armed) >= 0) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(armed));
        return;
    }

    const uint32_t step = GP4_GLOBAL(uint8_t, 0x0066d88c);
    r->ecx = (r->ecx & 0xffffff00u) | step;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(step, step));

    uint32_t flags;
    if (step == 0u) {
        flags = gp4::flags::logic8(step);
    } else if (step == 1u) {
        GP4_GLOBAL(uint8_t, 0x0066d88d) = 0u;
        gp4::call_regs(0x0051efa6, c);
        if (DueReached(&flags)) {
            c.eflags = gp4::flags::merge(c.eflags, flags);
            gp4::call_regs(0x00518d5a, c);
            flags = SetDueAfter(0x7d0u);
            GP4_GLOBAL(uint8_t, 0x0066d88c) = 2u;
        }
    } else if (step == 2u) {
        if (DueReached(&flags)) {
            c.eflags = gp4::flags::merge(c.eflags, flags);
            gp4::call_regs(0x00518dfd, c);
            c.eflags = gp4::flags::merge(c.eflags, SetDueAfter(0x1f40u));
            gp4::call_regs(0x004436b3, c);
            const uint32_t due = GP4_GLOBAL(uint32_t, 0x0066d844);
            c.eax = due + 0xfa0u;
            flags = gp4::flags::add32(due, 0xfa0u);
            GP4_GLOBAL(uint32_t, 0x0063b834) = c.eax;
            GP4_GLOBAL(uint8_t, 0x0066d88c) = 3u;
        }
    } else if (step == 3u) {
        gp4::call_regs(0x004436f9, c);
        if (DueReached(&flags)) {
            c.eflags = gp4::flags::merge(c.eflags, SetDueAfter(0x3e8u));
            GP4_GLOBAL(uint8_t, 0x0066d88d) = 1u;
            gp4::call_regs(0x0051efa6, c);
            flags = c.eflags;
            GP4_GLOBAL(uint8_t, 0x0066d88c) = 4u;
        }
    } else if (step == 4u) {
        if (DueReached(&flags)) {
            uint8_t lit = static_cast<uint8_t>(GP4_GLOBAL(uint8_t, 0x0066d88d) + 1u);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(lit, 5u));
            if (static_cast<int8_t>(lit) > 5) {
                lit = 5u;
            }
            GP4_GLOBAL(uint8_t, 0x0066d88d) = lit;
            c.eax = (c.eax & 0xffffff00u) | lit;
            gp4::call_regs(0x0051efa6, c);
            const uint32_t count = GP4_GLOBAL(uint8_t, 0x0066d88d);
            if (count == 5u) {
                c.eax = GP4_GLOBAL(uint32_t, 0x00679b1c);
                flags = SetDueAfter(c.eax);
                GP4_GLOBAL(uint8_t, 0x0066d88c) = 5u;
            } else {
                flags = SetDueAfter(0x3e8u);
            }
        }
    } else if (step == 5u) {
        gp4::call_regs(0x00443648, c);
        if (DueReached(&flags)) {
            GP4_GLOBAL(uint8_t, 0x0066d88d) = 0u;
            c.eflags = gp4::flags::merge(c.eflags, flags);
            gp4::call_regs(0x0051efa6, c);
            GP4_GLOBAL(uint32_t, 0x0066d838) = GP4_GLOBAL(uint32_t, 0x0066d814);
            gp4::call_regs(0x00443742, c);
            flags = SetDueAfter(0x5dcu);
            GP4_GLOBAL(uint8_t, 0x0066d88c) = 6u;
        }
    } else if (step == 6u) {
        gp4::call_regs(0x004435a5, c);
        if (DueReached(&flags)) {
            c.eflags = gp4::flags::merge(c.eflags, flags);
            gp4::call_regs(0x00443565, c);
            flags = c.eflags;
            GP4_GLOBAL(uint8_t, 0x0066d88c) = 0u;
        }
    } else {
        flags = gp4::flags::sub8(step, 6u);
        GP4_GLOBAL(uint8_t, 0x0066d88c) = 0u;
    }

    r->eax = c.eax;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->ebx = c.ebx;
    r->esi = c.esi;
    r->edi = c.edi;
    r->ebp = c.ebp;
    r->eflags = gp4::flags::merge(r->eflags, flags);
}
GP4_IMPL(0x00443abb, FUN_00443abb, "regs(eax:u32, ecx:u32, edx:u32) -> (eax, ecx, edx, esi, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=state_0066d8c0+state_0042595c+cars_0066fef0+carx_0042fe2f+carst_0040f6d0+flags_00408f7b+state_00413f28+cars_004436f9+cars_00443648+full_00518b09+chan_005188f5+chan_00518654+snd_00518758+sndsel_00518545+idx_0051efa6+clock_0066d814; gfields={0x007c2ea9:u8{0x80,0x80,0xff,0x81,0,0x7f}, 0x0066d88c:u8{=1,2,3,4,5,6,1,2,3,4,5,6,0,7,0xff}, 0x0066d844:u32{0,0,100,1000,30000,65536,0x80000000,0x7fffffff}, 0x0066d88d:u8{=0,1,2,3,4,4,4,5,6,0x7f,0xff}, 0x00852d6a:u8{0,0,1}, 0x007ad868:u8{0,1}, 0x007ab185:u8{0xff,0,1}, 0x00b1cc68:u32{0,1,0x12345678}, 0x0088f6f0:i32, 0x0088fc20:i32}")
