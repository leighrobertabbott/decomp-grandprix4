#include <gp4/gp4.h>
#include <gp4/flags.h>

// `pushal`; asks 0x00541d8d for the current slot id (al), clears (sets to 0xff) every entry of the
// 0x16-byte table at 0x007c2a1c equal to it, then runs 0x00540648 with ebx = the end of the table, ecx = 0
// and the flags of `or ecx, ecx`. `popal` restores the registers, not the flags.
// FUNCTION: GP4 0x00541a70
void __cdecl FUN_00541a70(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    gp4::call_regs(0x00541d8d, c);
    const uint8_t key = static_cast<uint8_t>(c.eax);
    uint8_t* const table = GP4_ARRAY(uint8_t, 0x007c2a1c);
    for (uint32_t i = 0; i != 0x16u; ++i) {
        if (table[i] == key) {
            table[i] = 0xffu;
        }
    }
    c.ebx = 0x007c2a1cu + 0x16u;
    c.ecx = 0u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(0u));
    gp4::call_regs(0x00540648, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00541a70, FUN_00541a70, "regs(eax:u32{0,1,0x1f1f,0xffffffff,5}, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=slots_00541d5a")
