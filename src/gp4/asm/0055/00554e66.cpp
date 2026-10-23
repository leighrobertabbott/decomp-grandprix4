#include <gp4/gp4.h>
#include <gp4/flags.h>

// Per-record colour pass over one 0x160-byte track ring record (edi), under pushal/popal (only the flags escape).
// The record after edi (+0x160) is wrapped inside the ring: below the lap end [0x866ecc] it stays, below the pit
// start [0x891500] the lap length [0x866ec4] is subtracted, below the pit end [0x866ef8] it stays, else it becomes
// the last pit record. That neighbour goes to 0x00551155 and (esi = 0x38) 0x00554ab1; the record itself to
// 0x00555226, 0x005552a6 and 0x005552e9. Then the shade bytes 0x00554e35 returns for the indices 0..9 are paired
// (high nibble from the even index, low nibble from the odd one) and merged into the record bytes +0x5c, +0x5d,
// +0x5b, +0x5e, +0x5f: a nibble is only filled in where the record's own nibble is still zero. 0x00554c0a closes the
// pass. The flags are those of the last flag writer before 0x00554c0a (the callees are flag neutral for it).
// FUNCTION: GP4 0x00554e66
void __cdecl FUN_00554e66(gp4::Regs* r) {
    using namespace gp4::flags;
    const uint32_t record = r->edi;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    uint32_t next = record + 0x160u;
    uint32_t arith = add32(record, 0x160u);
    const uint32_t lapEnd = GP4_GLOBAL(uint32_t, 0x00866ecc);
    arith = sub32(next, lapEnd);
    if (next >= lapEnd) {
        const uint32_t pitStart = GP4_GLOBAL(uint32_t, 0x00891500);
        arith = sub32(next, pitStart);
        if (next >= pitStart) {
            const uint32_t pitEnd = GP4_GLOBAL(uint32_t, 0x00866ef8);
            arith = sub32(next, pitEnd);
            if (next >= pitEnd) {
                next = pitEnd;
                arith = sub32(next, 0x160u);
                next -= 0x160u;
            }
        } else {
            const uint32_t length = GP4_GLOBAL(uint32_t, 0x00866ec4);
            arith = sub32(next, length);
            next -= length;
        }
    }

    c.edi = next;
    c.eflags = merge(c.eflags, arith);
    gp4::call_regs(0x00551155, c);
    c.esi = 0x38u;
    gp4::call_regs(0x00554ab1, c);
    c.edi = record;
    gp4::call_regs(0x00555226, c);
    gp4::call_regs(0x005552a6, c);
    gp4::call_regs(0x005552e9, c);

    static const uint32_t offsets[5] = {0x5cu, 0x5du, 0x5bu, 0x5eu, 0x5fu};
    for (uint32_t pair = 0; pair < 5u; ++pair) {
        const uint32_t off = offsets[pair];
        c.ebx = pair * 2u;
        gp4::call_regs(0x00554e35, c);
        const uint32_t first = c.eax;
        c.ebx = pair * 2u + 1u;
        gp4::call_regs(0x00554e35, c);
        const uint32_t second = c.eax;

        uint32_t dl = (first << 4) & 0xffu;
        uint32_t al = (second & 0xfu) | dl;
        uint32_t flags = logic8(al);

        uint8_t cell = GP4_FIELD(uint8_t, record, off);
        flags = logic8(cell & 0x0fu);
        if ((cell & 0x0fu) == 0u) {
            dl = al & 0x0fu;
            flags = logic8(dl);
            cell = static_cast<uint8_t>(cell | dl);
            GP4_FIELD(uint8_t, record, off) = cell;
            flags = logic8(cell);
        }
        flags = logic8(cell & 0xf0u);
        if ((cell & 0xf0u) == 0u) {
            dl = al & 0xf0u;
            flags = logic8(dl);
            cell = static_cast<uint8_t>(cell | dl);
            GP4_FIELD(uint8_t, record, off) = cell;
            flags = logic8(cell);
        }
        c.eax = (second & 0xffffff00u) | al;
        c.edx = (first & 0xffffff00u) | dl;
        c.eflags = merge(c.eflags, flags);
    }
    gp4::call_regs(0x00554c0a, c);

    r->eflags = merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00554e66, FUN_00554e66, "regs(edi:rec[0x8943a0,0x160,1..6]) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=geom_008943a0+span_00551227+w6_008943a0+words_008943a0; gfields={0x00866ecc:u32{=0x894660,0x8947c0,0x894920,0x894a80,0x894be0,0x894d40,0x894ea0}, 0x00891500:u32{=0x894500,0x894660,0x8947c0,0x894920,0x894a80,0x894be0,0x894d40}, 0x00866ef8:u32{=0x8947c0,0x894920,0x894a80,0x894be0,0x894d40,0x894ea0}, 0x00866ec4:u32{=0x160}, 0x008943fb*8/0x160:u8{=0,0x0f,0xf0,0x11,0,0x10,0x01}, 0x008943fc*8/0x160:u8{=0,0x0f,0xf0,0x11,0,0x10,0x01}, 0x008943fd*8/0x160:u8{=0,0x0f,0xf0,0x11,0,0x10,0x01}, 0x008943fe*8/0x160:u8{=0,0x0f,0xf0,0x11,0,0x10,0x01}, 0x008943ff*8/0x160:u8{=0,0x0f,0xf0,0x11,0,0x10,0x01}}")
