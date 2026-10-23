#include <gp4/gp4.h>
#include <gp4/flags.h>

// Menu item event handler, edx = event code, esi = the item record (+0xd width selector, +0x1f flag
// byte, +0x26 reference value), ebx = the cell it edits.
//   1: clears bit 7 of the item flags, compares the cell with the reference value (0x005398c4) and sets
//      bit 7 again when they are equal.
//   2: stores the reference value into the cell (0x00539a13), marks the first item of the menu whose
//      head is [0x0082fd34] (flag byte +0x1f: bit 5 cleared, bit 6 set) and hands the menu to the
//      stdcall 0x004fd260 (menu, 0, 0) inside pushal/popal.
//   5, 6: clears the flag 0x0082fd88.
// Always returns with edx = 0; the flags are those of the last flag writer on each path.
// FUNCTION: GP4 0x00538f2c
void __cdecl FUN_00538f2c(gp4::Regs* r) {
    const uint32_t event = r->edx;
    const uint32_t item = r->esi;
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    uint32_t arith;
    if (event == 1u) {
        GP4_FIELD(uint8_t, item, 0x1f) = static_cast<uint8_t>(GP4_FIELD(uint8_t, item, 0x1f) & 0x7fu);
        c.eax = GP4_FIELD(uint32_t, item, 0x26);
        gp4::call_regs(0x005398c4, c);
        r->eax = c.eax;
        arith = c.eflags;
        if ((c.eflags & gp4::ZF) != 0u) {
            const uint8_t marked = static_cast<uint8_t>(GP4_FIELD(uint8_t, item, 0x1f) | 0x80u);
            GP4_FIELD(uint8_t, item, 0x1f) = marked;
            arith = gp4::flags::logic8(marked);
        }
    } else if (event == 2u) {
        c.eax = GP4_FIELD(uint32_t, item, 0x26);
        gp4::call_regs(0x00539a13, c);

        const uint32_t menu = GP4_GLOBAL(uint32_t, 0x0082fd34);
        const uint32_t first = GP4_FIELD(uint32_t, menu, 0);
        GP4_FIELD(uint8_t, first, 0x1f) = static_cast<uint8_t>(GP4_FIELD(uint8_t, first, 0x1f) & 0xdfu);
        const uint8_t marked = static_cast<uint8_t>(GP4_FIELD(uint8_t, first, 0x1f) | 0x40u);
        GP4_FIELD(uint8_t, first, 0x1f) = marked;

        const uint32_t args[3] = {GP4_GLOBAL(uint32_t, 0x0082fd34), 0u, 0u};
        gp4::Regs d = c;
        d.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(marked));
        gp4::call_regs_stdcall(0x004fd260, d, args);
        arith = d.eflags;
        r->eax = c.eax;
    } else if (event == 5u) {
        arith = gp4::flags::sub32(event, 5u);
        GP4_GLOBAL(uint32_t, 0x0082fd88) = 0u;
    } else {
        arith = gp4::flags::sub32(event, 6u);
        if (event == 6u) {
            GP4_GLOBAL(uint32_t, 0x0082fd88) = 0u;
        }
    }
    r->edx = 0u;
    r->eflags = gp4::flags::merge(r->eflags, arith);
}
GP4_IMPL(0x00538f2c, FUN_00538f2c, "regs(eax:u32, edx:u32{1,2,5,6,0,3}, ebx:ptr[8]:{0:u32{=0,1,2,0x100,0x10000}}, esi:ptr[0x40]:{0xd:u8{=0,1,2,3}, 0x1f:u8, 0x26:u32{=0,1,2,0x100,0x10000}}) -> (eax, edx, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x0082fd34:u32{=0x84d8ec,0x84f066,0x85008f,0x85158e}, 0x0084d8ec:ptr[0x40]:{0:nptr[0x40]:{0xc:u8, 0x1f:u8}, 0xc:u8, 0x1f:u8}, 0x0084f066:ptr[0x40]:{0:nptr[0x40]:{0xc:u8, 0x1f:u8}, 0xc:u8, 0x1f:u8}, 0x0085008f:ptr[0x40]:{0:nptr[0x40]:{0xc:u8, 0x1f:u8}, 0xc:u8, 0x1f:u8}, 0x0085158e:ptr[0x40]:{0:nptr[0x40]:{0xc:u8, 0x1f:u8}, 0xc:u8, 0x1f:u8}}")
