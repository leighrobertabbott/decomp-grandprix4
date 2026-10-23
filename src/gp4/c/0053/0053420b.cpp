#include <gp4/gp4.h>
#include <gp4/flags.h>

// Looks up the control key `keyaddr` (the low byte of eax) in the key table (0x0052c689: eax, ebx, ecx = page,
// column offsets) and tests ebx.
static inline void lookup_key(gp4::Regs& c, uint32_t keyaddr) {
    c.eax = (c.eax & 0xffffff00u) | GP4_GLOBAL(uint8_t, keyaddr);
    gp4::call_regs(0x0052c689, c);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.ebx));
}

// esi = the 16-byte entry 0x007ab02c + (eax * 6 + ecx) * 0x10 of the two-page table; eax = its first dword.
static inline void select_entry(gp4::Regs& c) {
    c.eax = (c.eax * 6u + c.ecx) * 0x10u + 0x007ab02cu;
    c.esi = c.eax;
    c.eax = GP4_FIELD(uint32_t, c.esi, 0);
}

// Compares the entry value in eax with the blend of the pair (ebx, ecx) (0x00534538). Flags of the callee.
static inline void compare_pair(gp4::Regs& c, uint32_t gb, uint32_t gc, uint32_t eb, uint32_t ec) {
    const uint8_t mode = GP4_GLOBAL(uint8_t, 0x007ab0f1);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0u));
    if (mode != 0u) {
        c.ebx = GP4_GLOBAL(uint32_t, gb);
        c.ecx = GP4_GLOBAL(uint32_t, gc);
    } else {
        c.ebx = GP4_FIELD(uint32_t, c.esi, eb);
        c.ecx = GP4_FIELD(uint32_t, c.esi, ec);
    }
    gp4::call_regs(0x00534538, c);
}

// ecx = *p + delta, stored back; the flags of that add/sub.
static inline void adjust(gp4::Regs& c, uint32_t* p, int32_t delta) {
    c.ecx = *p;
    c.eflags = gp4::flags::merge(c.eflags, delta < 0 ? gp4::flags::sub32(c.ecx, static_cast<uint32_t>(-delta))
                                                      : gp4::flags::add32(c.ecx, static_cast<uint32_t>(delta)));
    c.ecx += static_cast<uint32_t>(delta);
    *p = c.ecx;
}

// Nudges the 16-byte control entries of the keys [0x007ab54a], [0x007ab550] and [0x007ab553] (when the key is in
// the table): each entry value is compared with the blend of its (+8, +4 / +0xc) pair (0x00534538) and, when the
// compare sets CF, the pair member is moved by 0x1e (or by 0xb4 in the global copy 0x007ab134.. used while the
// byte [0x007ab0f1] is set). Registers and flags come back as the last step leaves them.
// FUNCTION: GP4 0x0053420b
void __cdecl FUN_0053420b(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    lookup_key(c, 0x007ab54a);
    if (c.ebx != 0u) {
        select_entry(c);
        compare_pair(c, 0x007ab13c, 0x007ab138, 8, 4);
        if ((c.eflags & gp4::CF) != 0u) {
            const uint8_t mode = GP4_GLOBAL(uint8_t, 0x007ab0f1);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0u));
            if (mode != 0u) {
                adjust(c, &GP4_GLOBAL(uint32_t, 0x007ab138), -0xb4);
            } else {
                adjust(c, &GP4_FIELD(uint32_t, c.esi, 4), -0x1e);
            }
        }
        compare_pair(c, 0x007ab13c, 0x007ab134, 8, 0xc);
        if ((c.eflags & gp4::CF) != 0u) {
            const uint8_t mode = GP4_GLOBAL(uint8_t, 0x007ab0f1);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0u));
            if (mode != 0u) {
                adjust(c, &GP4_GLOBAL(uint32_t, 0x007ab134), 0xb4);
            } else {
                adjust(c, &GP4_FIELD(uint32_t, c.esi, 0xc), 0x1e);
            }
        }
    }

    lookup_key(c, 0x007ab550);
    if (c.ebx != 0u) {
        select_entry(c);
        compare_pair(c, 0x007ab144, 0x007ab140, 8, 4);
        if ((c.eflags & gp4::CF) != 0u) {
            const uint8_t mode = GP4_GLOBAL(uint8_t, 0x007ab0f1);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0u));
            if (mode != 0u) {
                adjust(c, &GP4_GLOBAL(uint32_t, 0x007ab140), -0x1e);
            } else {
                adjust(c, &GP4_FIELD(uint32_t, c.esi, 4), -0x1e);
            }
        }
    }

    lookup_key(c, 0x007ab553);
    if (c.ebx != 0u) {
        select_entry(c);
        compare_pair(c, 0x007ab14c, 0x007ab148, 8, 0xc);
        if ((c.eflags & gp4::CF) != 0u) {
            const uint8_t mode = GP4_GLOBAL(uint8_t, 0x007ab0f1);
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0u));
            if (mode != 0u) {
                adjust(c, &GP4_GLOBAL(uint32_t, 0x007ab148), 0x1e);
            } else {
                adjust(c, &GP4_FIELD(uint32_t, c.esi, 0xc), 0x1e);
            }
        }
    }
    *r = c;
}
GP4_IMPL(0x0053420b, FUN_0053420b, "regs(esi:u32) -> (eax, ebx, ecx, esi, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=ctl_007ab548+rows_007ab02c")
