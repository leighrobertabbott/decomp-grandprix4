#include <gp4/gp4.h>
#include <gp4/flags.h>

// One-bit logical right shift flags: CF = the bit shifted out, OF = the sign bit of the operand, the
// rest from the result (AF = 0).
static uint32_t shr1Flags(uint32_t value) {
    return gp4::flags::logic32(value >> 1) | ((value & 1u) != 0u ? gp4::flags::CF : 0u) |
           ((value >> 31) != 0u ? gp4::flags::OF : 0u);
}

// Circuit label (two pushal/popal blocks). The first block expands the name text of the current circuit
// ([0x007ad894] + 0xa7c, via 0x0054d1ad / 0x0054d7c0) into the buffer 0x00823100, appends "  (" , the
// circuit length word (entry +4 of the 12-byte table 0x007c3ae4, formatted by 0x0053afa7) and ")" and a
// NUL. The second block takes the four words at +4, +6, +8 and +0xa of the record esi, inserts them into
// the sorted draw list (0x00549db9), places the label at their midpoint (0x0054d70a) and prints the buffer
// (0x0054d707, 0x0054d211) between two 0x0054cb71 calls. Every register is restored; the flags are
// those the last callee leaves.
// FUNCTION: GP4 0x0053af0c
void __cdecl FUN_0053af0c(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    c.eax = 0u;
    gp4::call_regs(0x0054cb71, c);
    c.esi = GP4_GLOBAL(uint32_t, 0x007ad894) + 0xa7cu;
    gp4::call_regs(0x0054d1ad, c);
    c.edi = 0x00823100u;
    gp4::call_regs(0x0054d7c0, c);
    GP4_FIELD(uint8_t, c.edi, 0) = 0x20u;
    GP4_FIELD(uint8_t, c.edi, 1) = 0x20u;
    GP4_FIELD(uint8_t, c.edi, 2) = 0x28u;
    c.edi += 3u;
    const uint32_t entry = GP4_GLOBAL(uint32_t, 0x007ad894) * 0xcu + 0x007c3ae4u;
    c.eax = GP4_FIELD(uint16_t, entry, 4);
    gp4::call_regs(0x0053afa7, c);
    c.eax = (c.eax & 0xffffff00u) | 0x29u;
    GP4_FIELD(uint8_t, c.edi, 0) = 0x29u;
    c.edi += 1u;
    GP4_FIELD(uint8_t, c.edi, 0) = 0u;

    gp4::Regs d = *r;
    d.st_in = 0;
    d.st_out = 0;
    d.st_xin_mask = 0;
    d.st_xout_mask = 0;
    d.eflags = c.eflags;
    const uint32_t record = r->esi;
    d.ebx = GP4_FIELD(uint16_t, record, 4);
    d.eax = GP4_FIELD(uint16_t, record, 6);
    d.ebp = GP4_FIELD(uint16_t, record, 8);
    d.ecx = GP4_FIELD(uint16_t, record, 0xa);
    gp4::call_regs(0x00549db9, d);
    gp4::call_regs(0x0054a1d7, d);
    d.eflags = gp4::flags::merge(d.eflags, gp4::flags::add32(d.ebx, d.ebp));
    d.ebx += d.ebp;
    d.eflags = gp4::flags::merge(d.eflags, shr1Flags(d.ebx));
    d.ebx >>= 1;
    d.eflags = gp4::flags::merge(d.eflags, gp4::flags::add32(d.ecx, d.eax));
    d.ecx += d.eax;
    d.eflags = gp4::flags::merge(d.eflags, shr1Flags(d.ecx));
    d.ecx >>= 1;
    gp4::call_regs(0x0054d70a, d);
    d.esi = 0x00823100u;
    gp4::call_regs(0x0054d707, d);
    gp4::call_regs(0x0054d211, d);
    d.eax = 1u;
    gp4::call_regs(0x0054cb71, d);

    r->eflags = gp4::flags::merge(r->eflags, d.eflags);
}
GP4_IMPL(0x0053af0c, FUN_0053af0c, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:ptr[0x14]:bytes, edi:u32, ebp:u32) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=trk_007ad894+circ_007c3ae8+units_007ad8ac+cname_00838236+script_0053afa7+items_0054d7c0+list_00549db9+pool_00549db9")
