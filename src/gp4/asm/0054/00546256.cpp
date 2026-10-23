#include <gp4/gp4.h>
#include <gp4/flags.h>

// Writes the dword eax as eight upper-case hex digits at edi (high word first) through the word
// writer 0x00546266: the first run gets eax >> 16, the second the original eax. edi advances by
// eight, eax comes back unchanged and the flags are those of the second run.
// FUNCTION: GP4 0x00546256
void __cdecl FUN_00546256(gp4::Regs* r) {
    const uint32_t eax = r->eax;
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.eax = eax >> 16;
    gp4::call_regs(0x00546266, c);
    c.eax = eax;
    gp4::call_regs(0x00546266, c);
    r->edi = c.edi;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00546256, FUN_00546256, "regs(eax:u32, edi:ptr[0x40]:bytes) -> (edi, cf, pf, af, zf, sf, of)")
