#include <gp4/gp4.h>
#include <gp4/flags.h>

// Spark/effect emitter of one car record (esi). The effect object 12 (0x00866cc8) is fed with source records
// 0x00865f78..0x00865fa8 through 0x00552cfa, the per-wheel intensities [0x00866e18..0x00866e24] come from the
// four bytes of the car dword +0x240 (0x0044427d), and a pseudo-random state [0x00866dd0] (0..5) picks the
// link of the six-link chain the walk starts at.
namespace {

// Field `base` of the 0xe0-byte effect template at byte offset `offset` (kept out of line so that the field
// stays a base + index access instead of folding into an absolute address).
static __declspec(noinline) uint32_t* template_field(uint32_t base, uint32_t offset) {
    return reinterpret_cast<uint32_t*>(static_cast<uintptr_t>(base + offset));
}

enum : uint32_t {
    kState = 0x00866dd0, kBudget = 0x00866e10, kObjCcc = 0x00866ccc, kObjCec = 0x00866cec,
    kObjCfc = 0x00866cfc, kObjD00 = 0x00866d00, kObjD08 = 0x00866d08, kObjD3c = 0x00866d3c,
    kObjD40 = 0x00866d40, kSel = 0x0066d7a4, kCar = 0x00679d30
};

// The 'budget' step after a send: `jne` (ZF clear) and `jb` (CF set) of the callee flags end the walk, then
// `dec [budget]` ends it when the result is negative. Returns true when the walk ends.
static bool after_send(gp4::Regs& c, uint32_t state) {
    if ((c.eflags & gp4::flags::ZF) == 0u) {
        return true;
    }
    GP4_GLOBAL(uint32_t, kState) = state;
    if ((c.eflags & gp4::CF) != 0u) {
        return true;
    }
    const uint32_t old = GP4_GLOBAL(uint32_t, kBudget);
    GP4_GLOBAL(uint32_t, kBudget) = old - 1u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::dec32(old, c.eflags));
    return (c.eflags & gp4::flags::SF) != 0u;
}

// Scaled value of 0x0040824b: ((eax >> 8) * 0x2ba) >> 16, logical shift (flags of that shr are dropped by the
// compare that follows).
static uint32_t scaled_speed(gp4::Regs& c) {
    gp4::call_regs(0x0040824b, c);
    c.eax = (static_cast<uint32_t>(static_cast<int32_t>(c.eax) >> 8) * 0x2bau) >> 16;
    return c.eax;
}

static uint32_t flag_byte(const gp4::Regs& c) { return GP4_FIELD(uint8_t, c.esi, 0x8f); }

// Links 0 and 1 (bits 8 and 4): fixed offsets while the car is the selected one of the replay (mode 0xa0).
static bool link_fixed(gp4::Regs& c, uint32_t mask, uint32_t level, uint32_t src, uint32_t d08, uint32_t cec,
                       uint32_t state) {
    const uint32_t bits = flag_byte(c) & mask;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(bits));
    if (bits == 0u) {
        return false;
    }
    const uint32_t value = GP4_GLOBAL(uint32_t, level);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(value, 0x30u));
    if (static_cast<int32_t>(value) < 0x30) {
        return false;
    }
    const uint32_t s0 = GP4_GLOBAL(uint32_t, kObjD00);
    const uint32_t s1 = GP4_GLOBAL(uint32_t, kObjD08);
    const uint32_t s2 = GP4_GLOBAL(uint32_t, kObjCfc);
    const uint32_t s3 = GP4_GLOBAL(uint32_t, kObjD40);
    const uint32_t s4 = GP4_GLOBAL(uint32_t, kObjCcc);
    const uint8_t sel = GP4_GLOBAL(uint8_t, kSel);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(sel, 0xa0u));
    if (sel == 0xa0u) {
        const uint32_t car = GP4_GLOBAL(uint32_t, kCar);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.esi, car));
        if (c.esi == car) {
            GP4_GLOBAL(uint32_t, kObjD40) = 0u;
            GP4_GLOBAL(uint32_t, kObjD08) = d08;
            GP4_GLOBAL(uint32_t, kObjD00) = 0x2000u;
            GP4_GLOBAL(uint32_t, kObjD3c) = 0u;
            GP4_GLOBAL(uint32_t, kObjCec) = cec;
        }
    }
    c.eax = 0xcu;
    c.edx = src;
    gp4::call_regs(0x00552cfa, c);
    GP4_GLOBAL(uint32_t, kObjCcc) = s4;
    GP4_GLOBAL(uint32_t, kObjD40) = s3;
    GP4_GLOBAL(uint32_t, kObjCfc) = s2;
    GP4_GLOBAL(uint32_t, kObjD08) = s1;
    GP4_GLOBAL(uint32_t, kObjD00) = s0;
    return after_send(c, state);
}

// Links 2 and 3 (bits 2 and 1): need the scaled speed >= 0x1e; the template gets the speed as its duration.
static bool link_speed(gp4::Regs& c, uint32_t mask, uint32_t level, uint32_t src, uint32_t state) {
    const uint32_t bits = flag_byte(c) & mask;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(bits));
    if (bits == 0u) {
        return false;
    }
    const uint32_t value = GP4_GLOBAL(uint32_t, level);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(value, 0x30u));
    if (static_cast<int32_t>(value) < 0x30) {
        return true;  // jl lands on the `jne` with the flags of this compare: not equal, the walk ends
    }
    const uint32_t speed = scaled_speed(c);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(speed, 0x1eu));
    if (speed < 0x1eu) {
        return true;  // jb lands on the `jne` with not-equal flags
    }
    bool send = true;
    const uint8_t sel = GP4_GLOBAL(uint8_t, kSel);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(sel, 0xa0u));
    if (sel == 0xa0u) {
        const uint32_t car = GP4_GLOBAL(uint32_t, kCar);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.esi, car));
        if (c.esi == car) {
            send = false;
        }
    }
    if (send) {
        const uint32_t s0 = GP4_GLOBAL(uint32_t, kObjD00);
        const uint32_t s1 = GP4_GLOBAL(uint32_t, kObjD08);
        const uint32_t s2 = GP4_GLOBAL(uint32_t, kObjCfc);
        const uint32_t s3 = GP4_GLOBAL(uint32_t, kObjD40);
        const uint32_t s4 = GP4_GLOBAL(uint32_t, kObjCec);
        GP4_GLOBAL(uint32_t, kObjD40) = speed;
        GP4_GLOBAL(uint32_t, kObjD08) = 0u;
        GP4_GLOBAL(uint32_t, kObjCfc) = 0x8000u;
        GP4_GLOBAL(uint32_t, kObjD00) = 0u;
        GP4_GLOBAL(uint32_t, kObjD3c) = 0u;
        GP4_GLOBAL(uint32_t, kObjCec) = 0x64u;
        c.eax = 0xcu;
        c.edx = src;
        gp4::call_regs(0x00552cfa, c);
        GP4_GLOBAL(uint32_t, kObjCec) = s4;
        GP4_GLOBAL(uint32_t, kObjD40) = s3;
        GP4_GLOBAL(uint32_t, kObjCfc) = s2;
        GP4_GLOBAL(uint32_t, kObjD08) = s1;
        GP4_GLOBAL(uint32_t, kObjD00) = s0;
    }
    return after_send(c, state);
}

// Links 4 and 5 (bits 8 and 4 again): speed >= 100 sends a short, loud burst (object parameters 0xa / 0 / 0 /
// 0x6000). `equal_sends` = false skips the send for the selected car (link 4 moves on to link 5); true runs the
// follow-up test with the flags of the compare (link 5).
static bool link_burst(gp4::Regs& c, uint32_t mask, uint32_t level, uint32_t src, uint32_t state, bool equal_sends) {
    const uint32_t bits = flag_byte(c) & mask;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(bits));
    if (bits == 0u) {
        return false;
    }
    const uint32_t value = GP4_GLOBAL(uint32_t, level);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(value, 0x30u));
    if (static_cast<int32_t>(value) < 0x30) {
        return false;
    }
    const uint32_t speed = scaled_speed(c);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(speed, 0x64u));
    if (speed < 0x64u) {
        return false;
    }
    bool send = true;
    const uint8_t sel = GP4_GLOBAL(uint8_t, kSel);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(sel, 0xa0u));
    if (sel == 0xa0u) {
        const uint32_t car = GP4_GLOBAL(uint32_t, kCar);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.esi, car));
        if (c.esi == car) {
            if (!equal_sends) {
                return false;
            }
            send = false;
        }
    }
    if (send) {
        const uint32_t s0 = GP4_GLOBAL(uint32_t, kObjD00);
        const uint32_t s1 = GP4_GLOBAL(uint32_t, kObjD08);
        const uint32_t s2 = GP4_GLOBAL(uint32_t, kObjCfc);
        const uint32_t s3 = GP4_GLOBAL(uint32_t, kObjD40);
        const uint32_t s4 = GP4_GLOBAL(uint32_t, kObjCcc);
        GP4_GLOBAL(uint32_t, kObjCcc) = 0xau;
        GP4_GLOBAL(uint32_t, kObjD40) = 0u;
        GP4_GLOBAL(uint32_t, kObjD08) = 0u;
        GP4_GLOBAL(uint32_t, kObjD00) = 0x6000u;
        GP4_GLOBAL(uint32_t, kObjD3c) = 0u;
        c.eax = 0xcu;
        c.edx = src;
        gp4::call_regs(0x00552cfa, c);
        GP4_GLOBAL(uint32_t, kObjCcc) = s4;
        GP4_GLOBAL(uint32_t, kObjD40) = s3;
        GP4_GLOBAL(uint32_t, kObjCfc) = s2;
        GP4_GLOBAL(uint32_t, kObjD08) = s1;
        GP4_GLOBAL(uint32_t, kObjD00) = s0;
    }
    return after_send(c, state);
}

static bool run_link(gp4::Regs& c, uint32_t index) {
    switch (index) {
    case 0: return link_fixed(c, 8u, 0x00866e18, 0x00865f98, 0xffffd000u, 0x64u, 1u);
    case 1: return link_fixed(c, 4u, 0x00866e1c, 0x00865fa8, 0xfffff000u, 0x12cu, 2u);
    case 2: return link_speed(c, 2u, 0x00866e20, 0x00865f78, 3u);
    case 3: return link_speed(c, 1u, 0x00866e24, 0x00865f88, 4u);
    case 4: return link_burst(c, 8u, 0x00866e18, 0x00865f98, 5u, false);
    default: return link_burst(c, 4u, 0x00866e1c, 0x00865fa8, 0u, true);
    }
}

// After the last link: the walk starts over while a set bit has its level >= 0x30 and the clock
// [0x00866db8] has not fallen behind the template's next time.
static bool again(gp4::Regs& c) {
    static const uint32_t masks[4] = {8u, 4u, 2u, 1u};
    static const uint32_t levels[4] = {0x00866e18, 0x00866e1c, 0x00866e20, 0x00866e24};
    bool hit = false;
    for (uint32_t i = 0; i < 4u; ++i) {
        const uint32_t bits = flag_byte(c) & masks[i];
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(bits));
        if (bits == 0u) {
            continue;
        }
        const uint32_t value = GP4_GLOBAL(uint32_t, levels[i]);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(value, 0x30u));
        if (static_cast<int32_t>(value) >= 0x30) {
            hit = true;
            break;
        }
    }
    if (!hit) {
        return false;
    }
    c.eax = 0xa80u;
    c.edx = GP4_GLOBAL(uint32_t, 0x00866db8);
    const uint32_t limit = *template_field(0x008662b4, 0xa80u);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.edx, limit));
    return static_cast<int32_t>(c.edx) >= static_cast<int32_t>(limit);
}

}  // namespace

// FUNCTION: GP4 0x00553065
void __cdecl FUN_00553065(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.edx = 0xa80u;
    c.eax = *template_field(0x00866320, 0xa80u);
    *template_field(0x008662b4, 0xa80u) = c.eax;

    gp4::call_regs(0x0044427d, c);
    c.edx = c.eax & 0xffu;
    GP4_GLOBAL(uint32_t, 0x00866e18) = c.edx;
    c.eax >>= 8;
    c.edx = c.eax & 0xffu;
    GP4_GLOBAL(uint32_t, 0x00866e1c) = c.edx;
    c.eax >>= 8;
    c.edx = c.eax & 0xffu;
    GP4_GLOBAL(uint32_t, 0x00866e20) = c.edx;
    c.eax >>= 8;
    c.edx = c.eax & 0xffu;
    GP4_GLOBAL(uint32_t, 0x00866e24) = c.edx;

    c.edx = GP4_GLOBAL(uint32_t, 0x00866dd4);
    c.ebp = GP4_GLOBAL(uint32_t, 0x00866dd8);
    c.eax = GP4_GLOBAL(uint8_t, 0x00866dfa + c.edx);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.ebp, GP4_GLOBAL(uint32_t, 0x00866de0)));
    if (static_cast<int32_t>(c.ebp) < static_cast<int32_t>(GP4_GLOBAL(uint32_t, 0x00866de0))) {
        c.eax = 1u;
    }
    GP4_GLOBAL(uint32_t, 0x00866e10) = c.eax;

    gp4::call_regs(0x004015dc, c);
    c.eax = ((c.eax & 0xffu) * 3u) >> 7;
    GP4_GLOBAL(uint32_t, 0x00866dd0) = c.eax;

    uint32_t speed = scaled_speed(c);
    if (static_cast<int32_t>(speed) < 1) {
        speed = 1u;
    }
    if (static_cast<int32_t>(speed) > 0x64) {
        speed = 0x64u;
    }
    c.eax = speed;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(speed, 0xau));
    if (static_cast<int32_t>(speed) <= 0xa) {
        *r = c;
        return;
    }
    uint32_t duration;
    if (speed <= 0x14u) {
        GP4_GLOBAL(uint32_t, kObjCcc) = 0x32u;
        GP4_GLOBAL(uint32_t, kObjCfc) = 0x7000u;
        duration = 0x64u;
    } else if (speed <= 0x1eu) {
        GP4_GLOBAL(uint32_t, kObjCcc) = 0x32u;
        GP4_GLOBAL(uint32_t, kObjCfc) = 0x9000u;
        duration = 0x12cu;
    } else if (speed <= 0x28u) {
        GP4_GLOBAL(uint32_t, kObjCcc) = 0x14u;
        GP4_GLOBAL(uint32_t, kObjCfc) = 0xb000u;
        duration = 0x12cu;
    } else {
        GP4_GLOBAL(uint32_t, kObjCcc) = 0x14u;
        GP4_GLOBAL(uint32_t, kObjCfc) = 0x10000u;
        duration = (speed & 0xffff0000u) | static_cast<uint16_t>(speed * 0x1eu);
        if (static_cast<int32_t>(duration) > 0x7d0) {
            duration = 0x7d0u;
        }
    }
    GP4_GLOBAL(uint32_t, kObjD40) = duration;
    c.ebx = 0x21u;
    const uint64_t product = static_cast<uint64_t>(duration) * 0x21u;
    c.edx = static_cast<uint32_t>(product >> 32);
    c.eax = 0u - static_cast<uint32_t>(product);
    GP4_GLOBAL(uint32_t, kObjD08) = c.eax;
    GP4_GLOBAL(uint32_t, kObjCec) = 0x1f4u;

    uint32_t start = GP4_GLOBAL(uint32_t, kState);
    if (start >= 6u) {
        start = 5u;
    }
    c.eax = start * 4u + 0x005531d4u;

    for (;;) {
        for (uint32_t link = start; link < 6u; ++link) {
            if (run_link(c, link)) {
                *r = c;
                return;
            }
        }
        if (!again(c)) {
            break;
        }
        start = 0u;
    }
    *r = c;
}
GP4_IMPL(0x00553065, FUN_00553065, "regs(esi:ptr[0x260]:layout=fxowner_0055278a) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=sel_0051d809+state_0062d1b4+tbl_00854460+trackgeo_008943a0+tbl_00868598+state_0040705f+state_00407af6+state_0040759e+trackfar_008943a0+state_00406b0a+ring_00406ac7+bounds_00406a57+ring_00405a12+links_00405a12+pit_00406dbb+segflag_004381ab+w6_008943a0+fx_00866248+chain_00552cfa; gfields={0x0066d7a4:u8{=0xa0,0xa0,0,0x80}, 0x00866dd4:u32[0..7], 0x00866d28:u32{=0,0x40,0x40,0xff}, 0x00866cf4:u32{=1,2,3,5}}")
