#include <gp4/gp4.h>
#include <gp4/flags.h>

// Indexed table read kept out of line so the table base 0x00891bd0 (not the folded element address)
// stays visible, as in `mov eax, [eax*4 + 0x891bd0]`.
static __declspec(noinline) uint32_t tableEntry(const uint32_t* table, uint32_t index) {
    return table[index];
}

// When the mode byte [0x007a8df9] is 0xff: runs the flag-clearing routine 0x004815e0, then copies
// table entry 0x42 of 0x00891bd0 (word 0x00891cd8) into [0x00852d38] and leaves it in eax. Otherwise
// nothing happens and the flags are those of `cmp byte [0x7a8df9], 0xff`. After the call eax, ecx and
// edx and the flags are whatever the compiled routine left.
// FUNCTION: GP4 0x00517373
void __cdecl FUN_00517373(gp4::Regs* r) {
    const uint8_t mode = GP4_GLOBAL(uint8_t, 0x007a8df9);
    if (mode == 0xffu) {
        gp4::Regs c = *r;
        c.st_in = 0;
        c.st_out = 0;
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(mode, 0xffu));
        gp4::call_regs(0x004815e0, c);
        c.eax = tableEntry(GP4_ARRAY(uint32_t, 0x00891bd0), 0x42u);
        GP4_GLOBAL(uint32_t, 0x00852d38) = c.eax;
        r->eax = c.eax;
        r->ecx = c.ecx;
        r->edx = c.edx;
        r->eflags = c.eflags;
        return;
    }
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(mode, 0xffu));
}
GP4_IMPL(0x00517373, FUN_00517373, "regs(eax:u32) -> (eax, ecx, edx, cf, pf, af, zf, sf, of); gfields={0x007a8df9:u8{0xff,0xff,0,1}, 0x00a4df50:i32[0..19], 0x00645950:i32[1..20], 0x007c2e6c:u8{=0,1}}")
