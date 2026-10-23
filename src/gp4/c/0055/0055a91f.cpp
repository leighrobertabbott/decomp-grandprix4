#include <gp4/gp4.h>
#include <gp4/flags.h>

// Backward ring pass over the track-segment records of 0x160 bytes (lap start [0x00891504], pit start
// [0x00891500], wrap distance [0x00866ec4]). For ([0x008705e8] + 0x100 + 1) records, starting at the
// lap start and stepping BACKWARD (clamped at the pit start, wrapping by the distance below the lap
// start), a record whose byte +0x17 is 0x3c or more (and not below the running mark cl) raises the mark
// to that byte and remembers the record's byte +0x19; every record whose flag +0x1a bit 0 is SET and
// whose byte +0x20 is not above the mark gets +0x20 = mark and the low six bits of its word +0xc
// replaced by the remembered byte. The mark then counts down (floor 0). Records with +0x17 in 1..0x3b
// are skipped. The pass ends with the walk 0x0055a7d2 (pushal/popal restore every GPR; the flags are
// those that routine leaves).
// FUNCTION: GP4 0x0055a91f
void __cdecl FUN_0055a91f(gp4::Regs* r) {
    uint32_t edi = GP4_GLOBAL(uint32_t, 0x00891504);
    uint16_t dx = static_cast<uint16_t>(GP4_GLOBAL(uint16_t, 0x008705e8) + 0x100u);
    uint16_t cx = 0;
    uint16_t bp = 0;
    uint8_t al;
    uint8_t bl = 0;

    do {
        al = GP4_FIELD(uint8_t, edi, 0x17);
        bl = GP4_FIELD(uint8_t, edi, 0x19);
        if (al == 0u || al >= 0x3cu) {
            if (al != 0u && al >= static_cast<uint8_t>(cx)) {
                cx = static_cast<uint16_t>((cx & 0xff00u) | al);
                bp = bl;
            }
            if ((GP4_FIELD(uint8_t, edi, 0x1a) & 1u) != 0u && static_cast<uint8_t>(cx) >= GP4_FIELD(uint8_t, edi, 0x20)) {
                GP4_FIELD(uint8_t, edi, 0x20) = static_cast<uint8_t>(cx);
                GP4_FIELD(uint16_t, edi, 0x0c) = static_cast<uint16_t>((GP4_FIELD(uint16_t, edi, 0x0c) & 0xffc0u) | bp);
            }
            cx = static_cast<uint16_t>(cx - 1u);
            if (static_cast<int16_t>(cx) < 0) {
                cx = 0;
            }
        }
        if (edi < GP4_GLOBAL(uint32_t, 0x00891500)) {
            edi -= 0x160u;
            if (edi < GP4_GLOBAL(uint32_t, 0x00891504)) {
                edi += GP4_GLOBAL(uint32_t, 0x00866ec4);
            }
        } else {
            edi -= 0x160u;
            if (edi < GP4_GLOBAL(uint32_t, 0x00891500)) {
                edi = GP4_GLOBAL(uint32_t, 0x00891500);
            }
        }
        dx = static_cast<uint16_t>(dx - 1u);
    } while (static_cast<int16_t>(dx) >= 0);

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.eax = (r->eax & 0xffffff00u) | al;
    c.ebx = (r->ebx & 0xffff0000u) | bl;
    c.ecx = (r->ecx & 0xffff0000u) | cx;
    c.edx = (r->edx & 0xffff0000u) | dx;
    c.ebp = (r->ebp & 0xffff0000u) | bp;
    c.edi = edi;
    gp4::call_regs(0x0055a7d2, c);

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0055a91f, FUN_0055a91f, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=ring_008943a0+walk_0055a71c; gfields={0x008943b9*32/352:u8, 0x008943ac*32/352:u16}")
