#include <gp4/gp4.h>
#include <gp4/flags.h>

// Writes the word ax as four upper-case hex digits at edi (high byte first) through the byte writer
// 0x00546275 (`xchg al, ah` brings ah into al for the first call and back for the second); edi
// advances by four, eax comes back as the caller passed it and the flags are those of the second run.
// FUNCTION: GP4 0x00546266
void __cdecl FUN_00546266(gp4::Regs* r) {
    const uint32_t eax = r->eax;
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.eax = (eax & 0xffff0000u) | ((eax & 0xffu) << 8) | ((eax >> 8) & 0xffu);
    gp4::call_regs(0x00546275, c);
    c.eax = eax;
    gp4::call_regs(0x00546275, c);
    r->edi = c.edi;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00546266, FUN_00546266, "regs(eax:u32, edi:ptr[0x40]:bytes) -> (edi, cf, pf, af, zf, sf, of)")
