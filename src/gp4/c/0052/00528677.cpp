#include <gp4/gp4.h>
#include <gp4/flags.h>

// A nibble count minus one, held in a byte: a zero nibble wraps to 0xff and is clamped like any value above 10.
static inline uint8_t ClampTo10(uint8_t v) { return v > 10u ? static_cast<uint8_t>(10) : v; }

// Packs/unpacks four menu selections (each stored +1 in a nibble of the bytes 0x0081d21f and 0x0081d21d)
// into the bytes 0x0081e4ff..0x0081e502. A zero high nibble in [0x0081d21f] selects the defaults
// 5, 6, 4, 2 (the constant 0x6753 split into nibbles minus one); otherwise each nibble minus one is clamped to 10.
// The empty stub 0x00527f80 (eax = 0x2f8) and the screen runner 0x0053c8af (esi = 0x008472a2) then run, and the
// stored bytes are rebuilt from the (possibly changed) selections. The flags are those of the final `or` into
// [0x0081d21d]; eax keeps the screen runner's result except for al, which is the last nibble plus one.
// FUNCTION: GP4 0x00528677
void __cdecl FUN_00528677(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    if ((GP4_GLOBAL(uint8_t, 0x0081d21f) & 0xf0u) != 0u) {
        const uint8_t hi = static_cast<uint8_t>(GP4_GLOBAL(uint8_t, 0x0081d21f) & 0xf0u);
        GP4_GLOBAL(uint8_t, 0x0081e4ff) = ClampTo10(static_cast<uint8_t>((hi >> 4) - 1));
        GP4_GLOBAL(uint8_t, 0x0081e500) =
            ClampTo10(static_cast<uint8_t>((GP4_GLOBAL(uint8_t, 0x0081d21f) & 0x0fu) - 1));
        GP4_GLOBAL(uint8_t, 0x0081e501) =
            ClampTo10(static_cast<uint8_t>(((GP4_GLOBAL(uint8_t, 0x0081d21d) & 0xf0u) >> 4) - 1));
        GP4_GLOBAL(uint8_t, 0x0081e502) =
            ClampTo10(static_cast<uint8_t>((GP4_GLOBAL(uint8_t, 0x0081d21d) & 0x0fu) - 1));
    } else {
        GP4_GLOBAL(uint8_t, 0x0081e4ff) = 5;
        GP4_GLOBAL(uint8_t, 0x0081e500) = 6;
        GP4_GLOBAL(uint8_t, 0x0081e501) = 4;
        GP4_GLOBAL(uint8_t, 0x0081e502) = 2;
    }

    c.eax = 0x2f8u;
    gp4::call_regs(0x00527f80, c);
    c.esi = 0x008472a2u;
    gp4::call_regs(0x0053c8af, c);

    GP4_GLOBAL(uint8_t, 0x0081d21f) =
        static_cast<uint8_t>(static_cast<uint8_t>(GP4_GLOBAL(uint8_t, 0x0081e4ff) + 1u) << 4);
    GP4_GLOBAL(uint8_t, 0x0081d21f) |= static_cast<uint8_t>(GP4_GLOBAL(uint8_t, 0x0081e500) + 1u);
    GP4_GLOBAL(uint8_t, 0x0081d21d) =
        static_cast<uint8_t>(static_cast<uint8_t>(GP4_GLOBAL(uint8_t, 0x0081e501) + 1u) << 4);
    const uint8_t low = static_cast<uint8_t>(GP4_GLOBAL(uint8_t, 0x0081e502) + 1u);
    const uint8_t packed = static_cast<uint8_t>(GP4_GLOBAL(uint8_t, 0x0081d21d) | low);
    GP4_GLOBAL(uint8_t, 0x0081d21d) = packed;

    c.eax = (c.eax & 0xffffff00u) | low;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(packed));
    *r = c;
}
GP4_IMPL(0x00528677, FUN_00528677, "regs(edx:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70; gfields={0x0082fd3c:ptr[0x4000]:bytes, 0x0081d21f:u8{0x00,0x05,0x0f,0x10,0x11,0x1a,0x35,0xa0,0xb5,0xc1,0xcf,0xf0,0xff}, 0x0081d21d:u8{0x00,0x01,0x10,0x11,0x1a,0x57,0xa1,0xb1,0xc5,0xff}}; emu=skip:win32 PeekMessageA")
