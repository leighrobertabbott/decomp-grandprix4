#include <gp4/gp4.h>
#include <gp4/flags.h>

// 2-D overlay element draw thunk behind 0x0051d1d0 (byte-identical twin 0x0051d26d): ebp = element group,
// edx = record of the group, ebx = element record index (the records 0x0088ff50 + 32 * ebx), eax = frame.
// The record address ([0x00890a74 + ebp * 4] + 0x008904d4 + edx * 16) is the draw record. With the renderer
// flag [0x007ad869] set it goes to [0x00a69878], the element record and frame to [0x00a6987c]/[0x00a69880],
// the mark [0x006f3b7c] becomes 0xff and the compiled renderer 0x004a96a0 runs (ebp = the draw record).
// Without it the record's index k (+8) picks the pointer pair 0x00890498 + 8k: [[0x0089049c + 8k]] is copied
// to [0x008904d0] and the mark is set unless [[0x00890498 + 8k]] is -1. Everything runs inside pushal/popal,
// so only the flags survive: those of the renderer's last instruction, of `cmp edi, -1` when the cell is
// -1, otherwise of `cmp byte [0x007ad869], 0`.
// FUNCTION: GP4 0x0051d26d
void __cdecl FUN_0051d26d(gp4::Regs* r) {
    const uint32_t element = r->ebx;
    const uint32_t frame = r->eax;
    const uint32_t record = GP4_ARRAY(uint32_t, 0x00890a74)[r->ebp] + 0x008904d4u + (r->edx << 4);
    const uint8_t software = GP4_GLOBAL(uint8_t, 0x007ad869);
    uint32_t flags;

    if (software != 0u) {
        GP4_GLOBAL(uint32_t, 0x00a69878) = record;
        GP4_GLOBAL(uint8_t, 0x006f3b7c) = 0xff;
        GP4_GLOBAL(uint32_t, 0x00a6987c) = (element << 5) + 0x0088ff50u;
        GP4_GLOBAL(uint32_t, 0x00a69880) = frame;

        gp4::Regs c = *r;
        c.st_in = 0;
        c.st_out = 0;
        c.st_xin_mask = 0;
        c.st_xout_mask = 0;
        c.ebx = (element << 5) + 0x0088ff50u;
        c.ebp = record;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(software, 0u));
        gp4::call_regs(0x004a96a0, c);
        flags = c.eflags;
    } else {
        const uint32_t index = GP4_FIELD(uint32_t, record, 8);
        const uint32_t drawn = GP4_FIELD(uint32_t, GP4_ARRAY(uint32_t, 0x0089049c)[index * 2u], 0);
        GP4_GLOBAL(uint32_t, 0x008904d0) = drawn;
        const uint32_t cell = GP4_FIELD(uint32_t, GP4_ARRAY(uint32_t, 0x00890498)[index * 2u], 0);
        if (cell == 0xffffffffu) {
            flags = gp4::flags::sub32(cell, 0xffffffffu);
        } else {
            GP4_GLOBAL(uint8_t, 0x006f3b7c) = 0xff;
            flags = gp4::flags::sub8(software, 0u);
        }
    }

    r->eflags = gp4::flags::merge(r->eflags, flags);
}
GP4_IMPL(0x0051d26d, FUN_0051d26d, "regs(eax:u32[0..15], ebx:u32[0..40], edx:u32[0..4], ebp:u32[0..34]) -> (cf, pf, af, zf, sf, of); globals=layout=gfx_0051d1df")
