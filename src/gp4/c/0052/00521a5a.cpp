#include <gp4/gp4.h>
#include <gp4/flags.h>

// Publishes the current menu cursor cell for the record in esi, when it is the selected one
// ([0x00679d2c]) and the byte [0x0066d7a4] is clear. Under pushal/popal and with [0x0088fe12] = 0xff
// around the body: 0x005219bb loads the cell bytes 0x00893cf0..f5; the width
// ((b1 - b0) * [0x0088fec0] + b3 - b2, signed, clamped to 8..200) goes to 0x00893dfc and (low byte)
// 0x00866140, [0x0088febc] + 4 to 0x00893e00 and 0x00866141, and the cell bytes b0, b4, b2, b5 are copied
// to 0x0086613c, 0x0086613d, 0x0086613e, 0x0086613f and again to 0x0088fd94..97 with [0x00866130] = 1,
// before the (empty) redraw 0x0051d48a. Every register comes back; the flags are those of the last
// `add eax, 4` (or of the early test/compare that skips the body).
// FUNCTION: GP4 0x00521a5a
void __cdecl FUN_00521a5a(gp4::Regs* r) {
    const uint8_t locked = GP4_GLOBAL(uint8_t, 0x0066d7a4);
    if (locked != 0u) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(locked));
        return;
    }
    const uint32_t selected = GP4_GLOBAL(uint32_t, 0x00679d2c);
    if (r->esi != selected) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub32(r->esi, selected));
        return;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    GP4_GLOBAL(uint8_t, 0x0088fe12) = 0xffu;
    gp4::call_regs(0x005219bb, c);

    const int32_t span = static_cast<int32_t>(GP4_GLOBAL(uint8_t, 0x00893cf1)) -
                         static_cast<int32_t>(GP4_GLOBAL(uint8_t, 0x00893cf0));
    int32_t width = span * static_cast<int32_t>(GP4_GLOBAL(uint32_t, 0x0088fec0));
    width += static_cast<int32_t>(GP4_GLOBAL(uint8_t, 0x00893cf3));
    width -= static_cast<int32_t>(GP4_GLOBAL(uint8_t, 0x00893cf2));
    if (width < 8) {
        width = 8;
    }
    if (width > 0xc8) {
        width = 0xc8;
    }
    GP4_GLOBAL(int32_t, 0x00893dfc) = width;
    GP4_GLOBAL(uint8_t, 0x00866140) = static_cast<uint8_t>(width);

    const uint32_t top = GP4_GLOBAL(uint32_t, 0x0088febc);
    GP4_GLOBAL(uint32_t, 0x00893e00) = top + 4u;
    GP4_GLOBAL(uint8_t, 0x00866141) = static_cast<uint8_t>(top + 4u);

    const uint8_t b0 = GP4_GLOBAL(uint8_t, 0x00893cf0);
    const uint8_t b2 = GP4_GLOBAL(uint8_t, 0x00893cf2);
    const uint8_t b4 = GP4_GLOBAL(uint8_t, 0x00893cf4);
    const uint8_t b5 = GP4_GLOBAL(uint8_t, 0x00893cf5);
    GP4_GLOBAL(uint32_t, 0x00866130) = 1u;
    GP4_GLOBAL(uint8_t, 0x0086613c) = b0;
    GP4_GLOBAL(uint8_t, 0x0086613d) = b4;
    GP4_GLOBAL(uint8_t, 0x0086613f) = b5;
    GP4_GLOBAL(uint8_t, 0x0086613e) = b2;
    GP4_GLOBAL(uint8_t, 0x0088fd94) = b0;
    GP4_GLOBAL(uint8_t, 0x0088fd95) = b4;
    GP4_GLOBAL(uint8_t, 0x0088fd96) = b2;
    GP4_GLOBAL(uint8_t, 0x0088fd97) = b5;

    gp4::cdecl_<0x0051d48a, void>();
    GP4_GLOBAL(uint8_t, 0x0088fe12) = 0u;

    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::add32(top, 4u));
}
GP4_IMPL(0x00521a5a, FUN_00521a5a, "regs(esi:u32{=0,1}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=links_00521d6f+carbg_0066fef0+state_004059ef+player_0040f8d9+car_0052197e+cursor_005219bb; gfields={0x00679d2c:u32{=0}, 0x0066d7a4:u8{=0,0,0,1}, 0x0088fec0:i32{=0,1,2,5,-1,100}}")
