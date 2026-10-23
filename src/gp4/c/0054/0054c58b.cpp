#include <gp4/gp4.h>
#include <gp4/flags.h>

// Install-level setter: looks the token at esi up in the keyword table at 0x00833a44 with the matcher
// 0x0054c4d3 (carry clear = found, esi advanced past the token, eax = the entry). On a match the entry's
// value is clamped to 4 at most (unsigned) and stored as the byte [0x008339ae]. eax, esi and the flags
// are the matcher's, except that a match leaves the flags of `cmp eax, 4`; the other registers come
// back unchanged.
// FUNCTION: GP4 0x0054c58b
void __cdecl FUN_0054c58b(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.eax = 0x00833a44u;
    gp4::call_regs(0x0054c4d3, c);
    if ((c.eflags & gp4::flags::CF) == 0u) {
        uint32_t value = GP4_FIELD(uint32_t, c.eax, 4);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(value, 4u));
        if (value > 4u) {
            value = 4u;
        }
        c.eax = value;
        GP4_GLOBAL(uint8_t, 0x008339ae) = static_cast<uint8_t>(value);
    }
    r->eax = c.eax;
    r->esi = c.esi;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0054c58b, FUN_0054c58b, "regs(esi:ptr[0x10]:{0:u8{=0x61,0x62,0x20}, 1:u8{=0x61,0x62,0x20}, 2:u8{=0x20,0x0d,0x00,0x41}}) -> (eax, esi, cf, pf, af, zf, sf, of); gfields={0x00833a44*4/8:ptr[2]:u8{=0x61,0x62}, 0x00833a48*4/8:u32{=0,1,2,3,4,5,0xffffffff}}")
