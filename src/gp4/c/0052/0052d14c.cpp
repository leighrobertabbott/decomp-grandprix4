#include <gp4/gp4.h>
#include <gp4/flags.h>

// Driver-count caption (pushal/popal wrapper): the item record in esi (words +4, +6, +8, +0xa = ebx, eax, ebp, ecx)
// is inserted into the sorted draw list by 0x00549db9 and ebx = the midpoint (word +4 + word +8) >> 1 is kept as the
// text position. 0x0052ceef counts the driver flag bytes (eax = single, edx = both bits). The text at edi = 0x00823100
// is the decimal of eax (0x0054dac1); when the byte [0x007aafd3] is 0xff it continues with " (" + the decimal of
// edx + the script id 0xef; then a blank and the script id 0xec / 0xed / 0xee for a count of 0 / 1 / more. The text
// (esi = 0x00823100, ebx = the position) is drawn by 0x0054d707 / 0x0054d211. popal restores every general
// register; the flags are those 0x0054d211 leaves.
// FUNCTION: GP4 0x0052d14c
void __cdecl FUN_0052d14c(gp4::Regs* r) {
    const uint32_t item = r->esi;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.eax = 1u;
    gp4::call_regs(0x0054cb71, c);
    c.ebx = GP4_FIELD(uint16_t, item, 4);
    c.eax = GP4_FIELD(uint16_t, item, 6);
    c.ebp = GP4_FIELD(uint16_t, item, 8);
    c.ecx = GP4_FIELD(uint16_t, item, 0xa);
    gp4::call_regs(0x00549db9, c);
    gp4::call_regs(0x00531b3d, c);
    gp4::call_regs(0x0054d70a, c);

    const uint32_t sum = c.ebx + c.ebp;
    const uint32_t centre = sum >> 1;
    uint32_t arith = gp4::flags::logic32(centre);
    if ((sum & 1u) != 0u) {
        arith |= gp4::flags::CF;
    }
    if ((sum & 0x80000000u) != 0u) {
        arith |= gp4::flags::OF;
    }
    c.ebx = centre;
    c.eflags = gp4::flags::merge(c.eflags, arith);

    gp4::call_regs(0x0052ceef, c);
    const uint32_t single = c.eax;
    c.edi = 0x00823100u;
    gp4::call_regs(0x0054dac1, c);

    const uint8_t mode = GP4_GLOBAL(uint8_t, 0x007aafd3);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
    if (mode == 0xffu) {
        uint8_t* out = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(c.edi));
        out[0] = 0x20u;
        out[1] = 0x28u;
        c.edi += 2u;
        c.eax = c.edx;
        gp4::call_regs(0x0054dac1, c);
        c.esi = 0xefu;
        gp4::call_regs(0x0054d798, c);
    }
    *reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(c.edi)) = 0x20u;
    c.edi += 1u;

    c.eax = single;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(single, 1u));
    if (single == 1u) {
        c.esi = 0xedu;
    } else if (single > 1u) {
        c.esi = 0xeeu;
    } else {
        c.esi = 0xecu;
    }
    gp4::call_regs(0x0054d798, c);

    c.esi = 0x00823100u;
    c.ebx = centre;
    gp4::call_regs(0x0054d707, c);
    gp4::call_regs(0x0054d211, c);

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0052d14c, FUN_0052d14c, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, ebp:u32, esi:ptr[0x20]:{4:u16[0..300], 6:u16[0..300], 8:u16[0..300], 0xa:u16[0..300]}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=drv_005117d3+list_00549db9+pool_00549db9+mode_007aafd3+textout_0054d211; gfields={0x00835bf6*4/4:ptr[32]:u8{=0,1,2,3,5,6,7,8,9,0xa,0xb,0xc,0xd,0xe,0xf,0x10,0x11,0x12,0x13,0x14,0x20,0x41,0x7f,0x80,0xff}}")
