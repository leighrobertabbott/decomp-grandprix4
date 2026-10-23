#include <gp4/gp4.h>
#include <gp4/flags.h>

// Datalog channel row handler for an item whose cell (+0xe) is a list {+0 first, +4 count, +0xc record pointers}
// and whose +0x26 dword is the offset into it. 0x543794 registers the item's rectangle first (eax = key,
// ebx = x0, ebp = x1, ecx = y1). The record at list[first + offset] (when below the count) is looked at: with
// bit 7 of its byte +9 set the selection marks are stored through 0x531b03 / 0x531af4 / 0x531b2e (all inside a
// pushal/popal pair, so no register changes). ebx then moves on by 0x10 and 0x543682 draws the row for the
// record (edi = record, or -1 when the index is out of range). The flags are those the drawing leaves.
static __declspec(noinline) void MarkRecord(gp4::Regs c) {
    const uint32_t key = c.eax;
    gp4::call_regs(0x00531b03, c);
    const uint32_t saved = c.eax;
    c.eax = 0x3ffu;
    gp4::call_regs(0x00531af4, c);
    c.eax = key + 3u;
    c.ebx += 3u;
    c.ebp = c.ebx + 0xau;
    c.ecx = c.eax + 0xau;
    gp4::call_regs(0x00531b2e, c);
    c.eax = saved;
    gp4::call_regs(0x00531af4, c);
}

// FUNCTION: GP4 0x0054361f
void __cdecl FUN_0054361f(gp4::Regs* r) {
    gp4::Regs c = *r;
    gp4::call_regs(0x00543794, c);

    const uint32_t cell = GP4_FIELD(uint32_t, r->esi, 0xe);
    const uint32_t index = GP4_FIELD(uint32_t, r->esi, 0x26) + GP4_FIELD(uint32_t, cell, 0);
    const uint32_t count = GP4_FIELD(uint32_t, cell, 4);
    c.edx = index;
    if (index >= count) {
        c.edi = 0xffffffffu;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(index, count));
    } else {
        const uint32_t slot = index * 4u + 0xcu;
        c.edx = slot;
        const uint32_t record = GP4_FIELD(uint32_t, cell + slot, 0);
        c.edi = record;
        const uint32_t bits = GP4_FIELD(uint8_t, record, 9);
        if ((bits & 0x80u) != 0u) {
            MarkRecord(c);
        }
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(c.ebx, 0x10u));
        c.ebx += 0x10u;
    }
    gp4::call_regs(0x00543682, c);

    r->eax = c.eax;
    r->ebx = c.ebx;
    r->ecx = c.ecx;
    r->edx = c.edx;
    r->ebp = c.ebp;
    r->edi = c.edi;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0054361f, FUN_0054361f, "regs(ebx:u32, ecx:u32, edx:u32, esi:ptr[0x48]:{4*9/1:u8{=0,1,0xff}, 0xe:ptr[0x30]:{0:u32{=0,1,2}, 4:u32{=1,2,3,4}, 0xc*4/4:u32{=0x830bb4,0x830bd4,0x830bf4,0x830c14}}, 0x26:u32{=0,1,2,3}}) -> (eax, ebx, ecx, edx, ebp, edi, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=list_00549db9+script_0054d798+script_0052ad37+script_00543682+textout_0054d211+log_004fd730+chanrec_00830bb4+recs_005438a0; gfields={0x0082fd45:u8{=0,1,0xff}}")
