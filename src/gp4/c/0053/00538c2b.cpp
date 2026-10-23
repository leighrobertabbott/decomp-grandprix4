#include <gp4/gp4.h>
#include <gp4/flags.h>

// Copies the values of the in-use stream descriptors (0x28 bytes each from 0x008298b8, flag byte +0xd with bit 7 =
// valid, dword +0x14 the value) to the game's working globals, inside a pushal/popal pair:
//   0x00829930 -> [0x007a90f4] (a zero value first runs the empty routine 0x0054e232)
//   0x00829958 -> [0x007a90f8]      0x00829980 -> [0x007a8e6a]
//   0x005376aa runs, then 0x008299d0 -> [0x007a8e36], [0x007a8e3a] = its dword +0x10 and [0x007a8e3e] = both
//     added minus 1200000 (0 in all three when not valid)
//   0x008298e0 -> [0x008914e8]      0x00829908 -> [0x006975cc] and + [0x006b35f0] -> [0x006975d0] (0 when not valid)
//   0x008298b8 -> [0x007a93e0] and [0x00824578] (0 when not valid)
// popal restores every register; the flags are those of the last `test` (the 0x008298b8 flag byte).
static inline bool Valid(uint32_t descriptor) {
    return (GP4_FIELD(uint8_t, descriptor, 0xd) & 0x80u) != 0u;
}

// FUNCTION: GP4 0x00538c2b
void __cdecl FUN_00538c2b(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    if (Valid(0x00829930u)) {
        const uint32_t value = GP4_FIELD(uint32_t, 0x00829930u, 0x14);
        if (value == 0u) {
            gp4::cdecl_<0x0054e232, void>();
        }
        GP4_GLOBAL(uint32_t, 0x007a90f4) = value;
    }
    if (Valid(0x00829958u)) {
        GP4_GLOBAL(uint32_t, 0x007a90f8) = GP4_FIELD(uint32_t, 0x00829958u, 0x14);
    }
    if (Valid(0x00829980u)) {
        GP4_GLOBAL(uint32_t, 0x007a8e6a) = GP4_FIELD(uint32_t, 0x00829980u, 0x14);
    }

    gp4::call_regs(0x005376aa, c);

    if (Valid(0x008299d0u)) {
        const uint32_t start = GP4_FIELD(uint32_t, 0x008299d0u, 0x14);
        const uint32_t length = GP4_FIELD(uint32_t, 0x008299d0u, 0x10);
        GP4_GLOBAL(uint32_t, 0x007a8e36) = start;
        GP4_GLOBAL(uint32_t, 0x007a8e3a) = length;
        GP4_GLOBAL(uint32_t, 0x007a8e3e) = length + start - 0x124f80u;
    } else {
        GP4_GLOBAL(uint32_t, 0x007a8e36) = 0u;
        GP4_GLOBAL(uint32_t, 0x007a8e3a) = 0u;
        GP4_GLOBAL(uint32_t, 0x007a8e3e) = 0u;
    }
    if (Valid(0x008298e0u)) {
        GP4_GLOBAL(uint32_t, 0x008914e8) = GP4_FIELD(uint32_t, 0x008298e0u, 0x14);
    } else {
        GP4_GLOBAL(uint32_t, 0x008914e8) = 0u;
    }
    if (Valid(0x00829908u)) {
        const uint32_t value = GP4_FIELD(uint32_t, 0x00829908u, 0x14);
        GP4_GLOBAL(uint32_t, 0x006975cc) = value;
        GP4_GLOBAL(uint32_t, 0x006975d0) = value + GP4_GLOBAL(uint32_t, 0x006b35f0);
    } else {
        GP4_GLOBAL(uint32_t, 0x006975cc) = 0u;
        GP4_GLOBAL(uint32_t, 0x006975d0) = 0u;
    }
    const uint32_t last = GP4_FIELD(uint8_t, 0x008298b8u, 0xd) & 0x80u;
    if (last != 0u) {
        const uint32_t value = GP4_FIELD(uint32_t, 0x008298b8u, 0x14);
        GP4_GLOBAL(uint32_t, 0x007a93e0) = value;
        GP4_GLOBAL(uint32_t, 0x00824578) = value;
    } else {
        GP4_GLOBAL(uint32_t, 0x007a93e0) = 0u;
        GP4_GLOBAL(uint32_t, 0x00824578) = 0u;
    }
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(last));
}
GP4_IMPL(0x00538c2b, FUN_00538c2b, "regs() -> (cf, pf, af, zf, sf, of); gfields={0x008298c5*8/0x28:u8{=0,0x80,0xff,0x7f,1,0x80,0x80}, 0x008298cc*8/0x28:u32{=0,0,0x1234,0x10000,0xffffffff}, 0x008299e0:u32, 0x007a8e1c:u32{=0,1,5,0x20}, 0x007a8e20:u32{=0,1,5,0x20}, 0x007a8e24:u32{=0,1,0x10}, 0x006b35f0:u32}")
