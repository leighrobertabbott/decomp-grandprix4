#include <gp4/gp4.h>
#include <gp4/flags.h>

// Reads a record type from the text at esi: skips blanks (0x0054c53f), looks the token up in the keyword table
// at 0x0082724b with the matcher 0x0054c4d3 and stores the entry's value (1 when the token is not in the
// table) as the byte +5 of the record at ebx. The value 4 hands the rest of the line to the pair parser
// 0x00530a14. eax is the value, esi is advanced by the matcher; the flags are those of `cmp eax, 4`, or the
// parser's when it runs.
// FUNCTION: GP4 0x005309eb
void __cdecl FUN_005309eb(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x0054c53f, c);
    c.eax = 0x0082724bu;
    gp4::call_regs(0x0054c4d3, c);
    uint32_t value = 1u;
    if ((c.eflags & gp4::flags::CF) == 0u) {
        value = GP4_FIELD(uint32_t, c.eax, 4);
    }
    c.eax = value;
    GP4_FIELD(uint8_t, c.ebx, 5) = static_cast<uint8_t>(value);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(value, 4u));
    if (value == 4u) {
        gp4::call_regs(0x00530a14, c);
    }
    *r = c;
}
GP4_IMPL(0x005309eb, FUN_005309eb, "regs(ebx:ptr[0x440]:u32{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,2,3}, edx:u32, esi:ptr[0x40]:{0:u8{=0x61,0x62,0x20}, 1:u8{=0x61,0x62,0x20}, 2:u8{=0x20,0x0d,0x00,0x41}, 3:u8{=0x20,0x31,0x32}}) -> (eax, ecx, edx, esi, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x0082724b*2/8:ptr[2]:u8{=0x61,0x62}, 0x0082724f*2/8:u32{=1,2,3,4,4,0x100}}")
