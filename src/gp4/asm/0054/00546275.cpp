#include <gp4/gp4.h>
#include <gp4/flags.h>

// Writes the byte al as two upper-case hex digits at edi (high nibble, then low nibble) through the
// single-digit writer 0x00546285 and advances edi by two. eax is restored by that writer; the flags
// are those of its second run.
// FUNCTION: GP4 0x00546275
void __cdecl FUN_00546275(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.eax = (r->eax & 0xffffff00u) | ((r->eax & 0xffu) >> 4);
    gp4::call_regs(0x00546285, c);
    c.eax = r->eax;
    gp4::call_regs(0x00546285, c);
    r->edi = c.edi;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x00546275, FUN_00546275, "regs(eax:u32, edi:ptr[0x40]:bytes) -> (edi, cf, pf, af, zf, sf, of)")
