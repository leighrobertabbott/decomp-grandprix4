#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws four captions of a screen: a store of eax = 0x2108 by 0x0054cc96, then for the string indexes
// 0x8e7, 0x8e8 and 0x8e9 (each at the cursor x = [0x0081d1c8] + 0x26 and y = [0x0081d1cc] + 8, + 0x3a,
// + 0x6c) the sequence range-check y (0x0054cbd1), look the string up (0x0054d1ad), the empty
// routine 0x0054d708 and draw it (0x0054d211); then y = [0x0081d1cc] + 0x76 is checked and the five
// strings 0x99d..0x9a1 are set at x = [0x0081d1c8] + 0x30 stepping 0x28 (0x0054cbca stores x as the
// cursor, 0x0054d1a2 looks up and draws). Exit: eax = [0x0081d1cc] + 0x76, ebx = [0x0081d1c8] + 0xf8,
// edx = 0, esi = 0x9a2; the flags are those of the last `dec edx` (CF kept from `add esi, 1`).
// FUNCTION: GP4 0x0052a7e7
void __cdecl FUN_0052a7e7(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;

    c.eax = 0x2108u;
    gp4::call_regs(0x0054cc96, c);

    const uint32_t x = GP4_GLOBAL(uint32_t, 0x0081d1c8);
    c.ebx = x + 0x26u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(x, 0x26u));

    uint32_t y = GP4_GLOBAL(uint32_t, 0x0081d1cc);
    c.eax = y + 8u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(y, 8u));
    gp4::call_regs(0x0054cbd1, c);
    c.esi = 0x8e7u;
    gp4::call_regs(0x0054d1ad, c);
    gp4::call_regs(0x0054d708, c);
    gp4::call_regs(0x0054d211, c);

    y = GP4_GLOBAL(uint32_t, 0x0081d1cc);
    c.eax = y + 0x3au;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(y, 0x3au));
    gp4::call_regs(0x0054cbd1, c);
    c.esi = 0x8e8u;
    gp4::call_regs(0x0054d1ad, c);
    gp4::call_regs(0x0054d708, c);
    gp4::call_regs(0x0054d211, c);

    y = GP4_GLOBAL(uint32_t, 0x0081d1cc);
    c.eax = y + 0x6cu;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(y, 0x6cu));
    gp4::call_regs(0x0054cbd1, c);
    c.esi = 0x8e9u;
    gp4::call_regs(0x0054d1ad, c);
    gp4::call_regs(0x0054d708, c);
    gp4::call_regs(0x0054d211, c);

    y = GP4_GLOBAL(uint32_t, 0x0081d1cc);
    c.eax = y + 0x76u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(y, 0x76u));
    gp4::call_regs(0x0054cbd1, c);

    const uint32_t x2 = GP4_GLOBAL(uint32_t, 0x0081d1c8);
    c.ebx = x2 + 0x30u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(x2, 0x30u));
    c.esi = 0x99du;
    c.edx = 5u;
    do {
        gp4::call_regs(0x0054cbca, c);
        const uint32_t savedEsi = c.esi;
        gp4::call_regs(0x0054d1a2, c);
        c.esi = savedEsi;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.ebx, 0x28u));
        c.ebx += 0x28u;
        const uint32_t arith = gp4::flags::add32(c.esi, 1u);
        c.esi += 1u;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::dec32(c.edx, arith));
        c.edx -= 1u;
    } while (c.edx != 0u);

    *r = c;
}
GP4_IMPL(0x0052a7e7, FUN_0052a7e7, "regs(ebx:u32, ecx:u32, edx:u32) -> (eax, ebx, edx, esi, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_0054d798+textout_0054d211; gfields={0x00837be2*3/4:ptr[0x40]:u8{0x20,0x41,0x42,0}, 0x00837eba*5/4:ptr[0x40]:u8{0x20,0x41,0x42,0}, 0x00822248:i32, 0x00aa2d48:i32}")
