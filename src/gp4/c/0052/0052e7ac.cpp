#include <gp4/gp4.h>
#include <gp4/flags.h>

namespace F = gp4::flags;

// The record at 0x00826b7c and the table at 0x00824b60 are addressed as base + displacement in the
// original; the compiler would fold the constants into absolute addresses and hide the globals.
static __declspec(noinline) uint32_t loadDword(const uint8_t* base, uint32_t off) {
    return *reinterpret_cast<const uint32_t*>(base + off);
}
static __declspec(noinline) const uint8_t* offsetPtr(const uint8_t* base, uint32_t off) {
    return base + off;
}

// Returns the arithmetic flags the routine leaves (CF replaced by the closing clc/stc). The registers
// are saved and restored by the caller's pushal/popal, so only the flags and the callee calls matter.
static uint32_t matchName(gp4::Regs& c) {
    int32_t pos = static_cast<int32_t>(loadDword(GP4_ARRAY(const uint8_t, 0x00826b7c), 0x20));
    const uint32_t rec = GP4_GLOBAL(uint32_t, 0x00826d11);

    uint32_t fl = F::sub8(GP4_FIELD(uint8_t, rec, 0x54), 0xffu);
    if (GP4_FIELD(uint8_t, rec, 0x54) == 0xffu) {
        fl = F::sub32(static_cast<uint32_t>(pos), 4u);
        pos -= 4;
    }
    fl = F::sub8(GP4_FIELD(uint8_t, rec, 0x53), 0xffu);
    if (GP4_FIELD(uint8_t, rec, 0x53) == 0xffu) {
        fl = F::sub32(static_cast<uint32_t>(pos), 0x20u);
        pos -= 0x20;
    }
    fl = F::sub8(GP4_FIELD(uint8_t, rec, 0x56), 0xffu);
    if (GP4_FIELD(uint8_t, rec, 0x56) != 0xffu) {
        const int32_t lo = GP4_FIELD(int32_t, rec, 0x44);
        fl = F::sub32(static_cast<uint32_t>(pos), static_cast<uint32_t>(lo));
        if (pos < lo) return fl | 1u;
    }
    const int32_t hi = GP4_FIELD(int32_t, rec, 0x48);
    fl = F::sub32(static_cast<uint32_t>(pos), static_cast<uint32_t>(hi));
    if (pos > hi) return fl | 1u;

    const uint32_t used = loadDword(GP4_ARRAY(const uint8_t, 0x00824b60), 4);
    fl = F::sub32(used, 0x800u);
    if (used >= 0x800u) return fl | 1u;

    // find the '.' of the file name
    const uint8_t* text = offsetPtr(GP4_ARRAY(const uint8_t, 0x00826b7c), 0x2c);
    for (;;) {
        const uint8_t ch = *text++;
        fl = F::sub8(ch, 0x2eu);
        if (ch == 0x2eu) break;
        fl = F::logic8(ch);
        if (ch == 0u) return fl | 1u;
    }

    // compare the three characters after it with each enabled 4-byte pattern ('?' is a wildcard)
    uint32_t mask = GP4_GLOBAL(uint32_t, 0x00826cd2);
    const uint8_t* names = GP4_ARRAY(const uint8_t, 0x00826dbe);
    for (;;) {
        const uint32_t bit = mask & 1u;
        mask >>= 1;
        if (bit != 0u) {
            uint32_t i = 0u;
            for (;;) {
                c.eax = (c.eax & 0xffffff00u) | text[i];
                gp4::call_regs(0x0054d755, c);
                c.edx = (c.edx & 0xffffff00u) | (c.eax & 0xffu);
                c.eax = (c.eax & 0xffffff00u) | names[i];
                gp4::call_regs(0x0054d755, c);

                const uint32_t got = c.edx & 0xffu;
                bool same;
                if ((c.eax & 0xffu) == 0x3fu) {
                    if (GP4_GLOBAL(uint8_t, 0x00826cd6) != 0xffu) {
                        c.eax = (c.eax & 0xffffff00u) | got;
                        gp4::call_regs(0x0052f208, c);
                        same = (c.eflags & 1u) == 0u;
                    } else {
                        c.eax = GP4_GLOBAL(uint32_t, 0x007ad894);
                        gp4::call_regs(0x0052f4f9, c);
                        same = (c.eax & 0xffu) == got;
                    }
                } else {
                    same = (c.eax & 0xffu) == got;
                }
                if (!same) break;
                if (++i >= 3u) return F::sub32(3u, 3u) & ~1u;
            }
        }
        names += 4;
        fl = F::logic32(mask);
        if (mask == 0u) return fl | 1u;
    }
}

// Matches the extension of the name buffer against a mask of three-character patterns. Returns with CF
// clear when the position [0x00826b9c], adjusted for two flag bytes of the record at [0x00826d11],
// lies within the record's range, the table count [0x00824b64] is below 0x800 and the three characters
// after the '.' in the name at 0x00826ba8 equal (case-folded) an enabled pattern of the 4-byte entries
// from 0x00826dbe ('?' accepts a letter or digit, or the character derived from [0x007ad894]); CF set
// otherwise. pushal/popal keep every register; the other flags are those of the last flag writer.
// FUNCTION: GP4 0x0052e7ac
void __cdecl FUN_0052e7ac(gp4::Regs* r) {
    gp4::Regs c = *r;
    const uint32_t flags = matchName(c);
    r->eflags = F::merge(r->eflags, flags);
}
GP4_IMPL(0x0052e7ac, FUN_0052e7ac, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=lower_00833e18; gfields={0x00826b9c:i32{=-40,0,4,0x20,0x24,100}, 0x00826d11:ptr[0x80]:{0x44:i32{=-100,-40,0,4,0x20}, 0x48:i32{=0x20,50,100,200}, 0x53:u8{=0,0xff}, 0x54:u8{=0,0xff}, 0x56:u8{=0,0xff}}, 0x00824b64:u32{=0,100,0x7ff,0x800,0x1000}, 0x00826ba8*16/1:u8{=0x2e,0x6e,0x6e,0x61,0x61,0x3f,0}, 0x00826cd2:u32, 0x00826cd6:u8{=0,0xff}, 0x00826dbe*128/1:u8{=0x6e,0x61,0x3f,0x6e,0x61}, 0x007ad894:u32}")
