#include <gp4/gp4.h>
#include <gp4/flags.h>

// `pushal ; mov dword [0x82fcb4], 1 ; call 0x0053872f ; popal ; ret`: raises the dword flag 0x0082fcb4 and
// runs the table reset 0x0053872f. popal restores every general register, so only the flags of the
// callee's last flag writer remain.
// FUNCTION: GP4 0x0053871d
void __cdecl FUN_0053871d(gp4::Regs* r) {
    GP4_GLOBAL(uint32_t, 0x0082fcb4) = 1u;
    gp4::Regs c = *r;
    gp4::call_regs(0x0053872f, c);
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0053871d, FUN_0053871d, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32")
