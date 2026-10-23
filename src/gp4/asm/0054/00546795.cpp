#include <gp4/gp4.h>
#include <gp4/flags.h>

// Draws "<number><text>": builds the decimal digits of eax in the scratch buffer 0x00823100 (a single digit
// below 10, otherwise the quotient by 10 and the remainder, each stored as a whole dword whose upper bytes
// the next store overwrites), appends the string of text id eax + 0x45 (the pointer table lookup 0x0054d1ad),
// terminates it and draws the buffer with 0x0054d211. eax comes back 0, esi is the buffer, edi the end of the
// copied source; the flags are those 0x0054d211 leaves after the `xor eax, eax`.
// FUNCTION: GP4 0x00546795
void __cdecl FUN_00546795(gp4::Regs* r) {
    const int32_t number = static_cast<int32_t>(r->eax);
    uint32_t out = 0x00823100u;

    if (number < 10) {
        GP4_FIELD(uint32_t, out, 0) = static_cast<uint32_t>(number) + 0x30u;
    } else {
        const int32_t tens = number / 10;
        const int32_t units = number % 10;
        if (tens != 0) {
            GP4_FIELD(uint32_t, out, 0) = static_cast<uint32_t>(tens) + 0x30u;
            out += 1u;
        }
        GP4_FIELD(uint32_t, out, 0) = static_cast<uint32_t>(units) + 0x30u;
    }
    out += 1u;

    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.esi = r->eax + 0x45u;
    gp4::call_regs(0x0054d1ad, c);

    uint32_t source = c.esi;
    uint8_t ch = GP4_FIELD(uint8_t, source, 0);
    while (ch != 0u) {
        GP4_FIELD(uint8_t, out, 0) = ch;
        out += 1u;
        source += 1u;
        ch = GP4_FIELD(uint8_t, source, 0);
    }
    GP4_FIELD(uint8_t, out, 0) = 0u;

    c.eax = 0u;
    c.edi = source;
    c.esi = 0x00823100u;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(0u));
    gp4::call_regs(0x0054d211, c);

    r->eax = 0u;
    r->esi = 0x00823100u;
    r->edi = source;
    r->eflags = c.eflags;
}
GP4_IMPL(0x00546795, FUN_00546795, "regs(eax:i32{=0,1,5,9,10,11,25,99,100,0x7f,0x123,0xbf0}) -> (eax, esi, edi, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_all_00835846+textout_0054d211")
