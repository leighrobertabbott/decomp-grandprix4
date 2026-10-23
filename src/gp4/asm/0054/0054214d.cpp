#include <gp4/gp4.h>
#include <gp4/flags.h>

// Datalog screen event handler, edx = event code, esi = value record (+0xd width selector, +0x1f flag
// byte, +0x26 reference value), ebx = the cell the record edits.
//   1: clears bit 7 of the record flags, compares the cell with the reference value (0x005398c4) and
//      sets bit 7 again when they are equal.
//   2: stores the reference value into the cell (0x00539a13), orders the pointer table at 0x00830b0c
//      by the mode byte at 0x008310b4 (0: 0x00542257, 1: 0x005421e5, else 0x00542224) and hands the
//      table (count, pointers) to the stdcall 0x004fe110 inside pushal/popal; eax is left holding the
//      jump-table slot address 0x00542190 + 4 * min(mode, 2).
//   5, 6: clears the flag 0x0082fd88.
// Always returns with edx = 0; the flags are those of the last flag writer on each path.
// FUNCTION: GP4 0x0054214d
void __cdecl FUN_0054214d(gp4::Regs* r) {
    const uint32_t code = r->edx;
    const uint32_t record = r->esi;
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    uint32_t arith;
    if (code == 1u) {
        GP4_FIELD(uint8_t, record, 0x1f) = static_cast<uint8_t>(GP4_FIELD(uint8_t, record, 0x1f) & 0x7fu);
        c.eax = GP4_FIELD(uint32_t, record, 0x26);
        gp4::call_regs(0x005398c4, c);
        r->eax = c.eax;
        arith = c.eflags;
        if ((c.eflags & gp4::ZF) != 0u) {
            const uint8_t flagByte = static_cast<uint8_t>(GP4_FIELD(uint8_t, record, 0x1f) | 0x80u);
            GP4_FIELD(uint8_t, record, 0x1f) = flagByte;
            arith = gp4::flags::logic8(flagByte);
        }
    } else if (code == 2u) {
        c.eax = GP4_FIELD(uint32_t, record, 0x26);
        gp4::call_regs(0x00539a13, c);

        const uint32_t mode = GP4_GLOBAL(uint8_t, 0x008310b4);
        const uint32_t slot = (mode < 3u) ? mode : 2u;
        gp4::Regs s = c;
        s.eax = (slot << 2) + 0x00542190u;
        if (mode == 0u) {
            gp4::call_regs(0x00542257, s);
        } else if (mode == 1u) {
            gp4::call_regs(0x005421e5, s);
        } else {
            gp4::call_regs(0x00542224, s);
        }

        int32_t* const table = GP4_ARRAY(int32_t, 0x00830b00);
        const uint32_t args[2] = {static_cast<uint32_t>(table[1]), reinterpret_cast<uintptr_t>(table + 3)};
        gp4::Regs d = s;
        d.eflags = gp4::flags::merge(s.eflags, gp4::flags::sub32(reinterpret_cast<uintptr_t>(table), 0u));
        gp4::call_regs_stdcall(0x004fe110, d, args);
        arith = d.eflags;
        r->eax = s.eax;
    } else {
        if (code == 5u) {
            arith = gp4::flags::sub32(code, 5u);
            GP4_GLOBAL(uint32_t, 0x0082fd88) = 0u;
        } else {
            arith = gp4::flags::sub32(code, 6u);
            if (code == 6u) {
                GP4_GLOBAL(uint32_t, 0x0082fd88) = 0u;
            }
        }
    }
    r->edx = 0u;
    r->eflags = gp4::flags::merge(r->eflags, arith);
}
GP4_IMPL(0x0054214d, FUN_0054214d, "regs(eax:u32, edx:u32{1,2,5,6,0,3}, ebx:ptr[8]:{0:u32{=0,1,2,0x100,0x10000}}, esi:ptr[0x40]:{0xd:u8{=0,1,2,3}, 0x1f:u8, 0x26:u32{=0,1,2,0x100,0x10000}}) -> (eax, edx, cf, pf, af, zf, sf, of); globals=layout=sort_00542224+sortkeys_005421e5+script_0054d798+script_0052ad37; gfields={0x00a69878:u32, 0x00830b04:u32{=0,1,2,3,4,5,8,12,40}, 0x008310b4:u8{=0,1,2,3,7}}")
