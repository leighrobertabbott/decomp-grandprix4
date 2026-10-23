#include <gp4/gp4.h>
#include <gp4/flags.h>

// Distance text callback: scales eax by 0x3e80 / 0x14a00 (kilometres, text id 0x14) or, when the word
// [0x007ad8ac] is nonzero, by 0x3e80 / 0xcd0d (miles, text id 0x15), formats the quotient into the
// buffer at edi with 0x0054db64 (edx = 3, ebx = the divisor with bh cleared), appends a space and then
// expands the unit text of esi (0x0054d1ad looks the id up, 0x0054d7c0 interprets the script).
// Registers and flags thread through the callees.
// FUNCTION: GP4 0x0053afa7
void __cdecl FUN_0053afa7(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;

    uint32_t divisor = 0x00014a00u;
    uint32_t unit = 0x14u;
    const uint16_t miles = GP4_GLOBAL(uint16_t, 0x007ad8ac);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub16(miles, 0u));
    if (miles != 0u) {
        divisor = 0x0000cd0du;
        unit = 0x15u;
    }
    c.ecx = 0x3e80u;
    const uint64_t product = static_cast<uint64_t>(c.eax) * 0x3e80u;
    const uint32_t high = static_cast<uint32_t>(product >> 32);
    c.eflags = gp4::flags::merge(
        c.eflags, gp4::flags::logic32(static_cast<uint32_t>(product)) |
                      (high != 0u ? (gp4::flags::CF | gp4::flags::OF) : 0u));
    uint32_t remainder;
    c.eax = gp4::div64(product, divisor, &remainder);
    c.edx = remainder;
    c.ebx = divisor & 0xffff00ffu;
    c.edx = 3u;
    c.esi = unit;
    gp4::call_regs(0x0054db64, c);

    c.eax = (c.eax & 0xffffff00u) | 0x20u;
    GP4_FIELD(uint8_t, c.edi, 0) = 0x20u;
    c.edi += 1u;
    gp4::call_regs(0x0054d1ad, c);
    gp4::call_regs(0x0054d7c0, c);
    *r = c;
}
GP4_IMPL(0x0053afa7, FUN_0053afa7, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:ptr[0x400]:bytes, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=items_0054d7c0+script_0053afa7; gfields={0x007ad8ac:u16{=0,1,0xffff}}")
