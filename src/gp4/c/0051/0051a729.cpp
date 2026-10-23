#include <gp4/gp4.h>
#include <gp4/flags.h>

// Per-frame sound pass over the 22 car records at 0x0066fef0 (stride 0x41c). For each record it
// resolves the record's 0xa8-byte sound snapshot entry (0x418901: esi = record, returns the entry
// address in eax -> ebx), compares the selected car pointer [0x00679d30] with the record (eax = 1/0),
// and while the sound-enable byte [0x007ad868] is zero it snapshots state into the 0x00b1d3ec block
// (0x0051a6c7) and calls the back-end stub 0x0045fb10(index, is_selected, entry) between a
// pushal/popal pair. After the loop, with the byte still zero, it runs 0x0050a020 (pushal/popal).
// The registers on return are the loop leftovers (esi past the last record, edx = 22, ecx = 0,
// ebx = last entry, eax = last selected flag); the flags are those of the final
// `cmp byte [0x007ad868], 0`, or of 0x0050a020 when it ran.
// FUNCTION: GP4 0x0051a729
void __cdecl FUN_0051a729(gp4::Regs* r) {
    uint32_t record = 0x0066fef0u;
    uint32_t entry = 0u;
    uint32_t selected = 0u;
    uint32_t index = 0u;
    uint32_t flags = r->eflags;

    for (uint32_t count = 0x16u; count != 0u; --count) {
        gp4::Regs c = *r;
        c.st_in = 0;
        c.st_out = 0;
        c.esi = record;
        gp4::call_regs(0x00418901, c);
        entry = c.eax;

        selected = GP4_GLOBAL(uint32_t, 0x00679d30) == record ? 1u : 0u;

        const uint32_t mode = GP4_GLOBAL(uint8_t, 0x007ad868);
        flags = gp4::flags::merge(flags, gp4::flags::sub8(mode, 0u));
        if (mode == 0u) {
            gp4::Regs s = *r;
            s.st_in = 0;
            s.st_out = 0;
            s.eflags = flags;
            gp4::call_regs(0x0051a6c7, s);
            flags = s.eflags;
            gp4::stdcall_<0x0045fb10, uint32_t>(index, selected, entry);
        }

        record += 0x41cu;
        ++index;
    }

    const uint32_t mode = GP4_GLOBAL(uint8_t, 0x007ad868);
    flags = gp4::flags::merge(flags, gp4::flags::sub8(mode, 0u));
    if (mode == 0u) {
        gp4::Regs t = *r;
        t.st_in = 0;
        t.st_out = 0;
        t.eflags = flags;
        gp4::call_regs(0x0050a020, t);
        flags = t.eflags;
    }

    r->eax = selected;
    r->ebx = entry;
    r->ecx = 0u;
    r->edx = index;
    r->esi = record;
    r->eflags = gp4::flags::merge(r->eflags, flags);
}
GP4_IMPL(0x0051a729, FUN_0051a729, "regs() -> (eax, ebx, ecx, edx, esi, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=carbg_0066fef0+state_00418d27+box_00550798+sndgate_0051a78d+player_0040f8d9")
