#include <gp4/gp4.h>
#include <gp4/flags.h>

// Order-list rebuild (pushal/popal wrapper): the 22 sort-key dwords at 0x007c3184 are copied to the two key
// tables 0x007c30d4 and 0x00675970 (the latter is the table the order sort indexes), then the car-code list is
// packed (0x00520054), copied to 0x00675958 (0x00522bb8) and sorted by the keys (0x0052286e). popal restores every
// general register; the flags are those 0x0052286e leaves.
// FUNCTION: GP4 0x0052283a
void __cdecl FUN_0052283a(gp4::Regs* r) {
    const uint32_t* source = GP4_ARRAY(uint32_t, 0x007c3184);
    uint32_t* first = GP4_ARRAY(uint32_t, 0x007c30d4);
    uint32_t* second = GP4_ARRAY(uint32_t, 0x00675970);
    uint32_t value = 0u;
    for (uint32_t i = 0u; i != 0x16u; ++i) {
        value = source[i];
        first[i] = value;
        second[i] = value;
    }

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.esi = 0x16u;
    c.ecx = 0u;
    c.eax = value;
    gp4::call_regs(0x00520054, c);
    gp4::call_regs(0x00522bb8, c);
    gp4::call_regs(0x0052286e, c);

    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0052283a, FUN_0052283a, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x007ad8b2:u8{=0xff,0xff,0}, 0x007c2a48*22/1:u8{=1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,0x41,0x96,0xc5,0x7f}, 0x007c2a74*22/1:u8{=0,1,1,1}, 0x007c3184*22/4:i32}")
