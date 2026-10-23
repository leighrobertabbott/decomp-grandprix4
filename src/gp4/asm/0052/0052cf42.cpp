#include <gp4/gp4.h>
#include <gp4/flags.h>

// Prints two driver-count captions for the box record (esi) at x = word +4, y = word +6 and y + 0x1a (the
// words +4, +6, +8, +0xa are loaded into ebx, eax, ebp, ecx and queued with 0x00549db9; 0x00531b3d is a bare
// `ret`). Each row counts, among the 22 flag bytes at 0x007c2a48, those whose top two bits equal dl (0x80
// for the first row, 0xc0 for the second) into dh, and keeps the last such byte in ah. The cursor is set
// with 0x0054cb7e (ebx, eax), then the text is built at 0x00823100 by the script interpreter 0x0054d798:
// script 0xe4 when no byte matches, script (ah & 0x3f) + 0xb8f when exactly one does, and for several the
// decimal count dh is written first (0x0054dac1, eax = dh) followed by script 0xe5; it is printed with
// 0x0054d211. ebx, eax and edx are saved around each row (eax + 0x1a, dl + 0x40 for the next); the other
// registers keep whatever the callees leave. After the second row 0x0054cb71 is called with eax = 1.
// pushal/popal restore every register; the flags are those of the final `cmp dl, 0xc0` (dl = 0).
// FUNCTION: GP4 0x0052cf42
void __cdecl FUN_0052cf42(gp4::Regs* r) {
    const uint32_t record = r->esi;
    const uint8_t* flagBytes = GP4_ARRAY(uint8_t, 0x007c2a48);

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.ebx = GP4_FIELD(uint16_t, record, 4);
    c.eax = GP4_FIELD(uint16_t, record, 6);
    c.ebp = GP4_FIELD(uint16_t, record, 8);
    c.ecx = GP4_FIELD(uint16_t, record, 0xa);
    gp4::call_regs(0x00549db9, c);
    gp4::call_regs(0x00531b3d, c);

    c.edx = (c.edx & 0xffffff00u) | 0x80u;
    uint32_t arith;
    do {
        const uint32_t savedEdx = c.edx;
        const uint32_t savedEax = c.eax;
        const uint32_t savedEbx = c.ebx;
        gp4::call_regs(0x0054cb7e, c);

        const uint32_t kind = c.edx & 0xffu;
        uint32_t low = 0u;
        uint32_t high = (c.eax >> 8) & 0xffu;
        uint32_t count = 0u;
        for (uint32_t i = 0u; i != 0x16u; ++i) {
            low = flagBytes[i] & 0xc0u;
            if (low != 0u && low == kind) {
                high = flagBytes[i];
                count += 1u;
            }
        }
        c.eax = (c.eax & 0xffff0000u) | (high << 8) | low;
        c.ebx = 0x007c2a48u + 0x16u;
        c.ecx = 0u;
        c.edx = (c.edx & 0xffff00ffu) | (count << 8);
        c.edi = 0x00823100u;

        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(count, 1u));
        if (count == 1u) {
            c.esi = high & 0x3fu;
            c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.esi, 0xb8fu));
            c.esi += 0xb8fu;
            gp4::call_regs(0x0054d798, c);
        } else if (count > 1u) {
            c.eax = count;
            gp4::call_regs(0x0054dac1, c);
            c.esi = 0xe5u;
            gp4::call_regs(0x0054d798, c);
        } else {
            c.esi = 0xe4u;
            gp4::call_regs(0x0054d798, c);
        }

        c.esi = 0x00823100u;
        gp4::call_regs(0x0054d211, c);

        c.ebx = savedEbx;
        c.eax = savedEax;
        c.edx = savedEdx;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.eax, 0x1au));
        c.eax += 0x1au;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add8(c.edx & 0xffu, 0x40u));
        c.edx = (c.edx & 0xffffff00u) | ((c.edx + 0x40u) & 0xffu);
        arith = gp4::flags::sub8(c.edx & 0xffu, 0xc0u);
        c.eflags = gp4::flags::merge(c.eflags, arith);
    } while ((c.edx & 0xffu) == 0xc0u);

    c.eax = 1u;
    gp4::call_regs(0x0054cb71, c);

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0052cf42, FUN_0052cf42, "regs(edx:u32, esi:ptr[0x10]:{4:u16,6:u16,8:u16,0xa:u16}) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_00549db9+pool_00549db9+textout_0054d211+script_all_00835846; gfields={0x007c2a48*22/1:u8{=0,0,0,0,0,0,0,0,0,0,0x80,0xc0,0xbf,0xc1,0x40}, 0x00822248:i32{=0,100,0x4000,0x8000,0x10000,0x10100}}")
