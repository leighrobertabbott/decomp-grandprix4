#include <gp4/gp4.h>

// Case 5 of the menu-kind dispatcher 0x0054fd4d (byte-identical twin of 0x0054fd86): `call 0x0053ca14
// ; ret`. Tail wrapper over the menu-close routine, which returns at once when there is no current
// menu ([0x0082fd34] == 0); every register and flag comes straight back from it.
// FUNCTION: GP4 0x0054fd9a
void __cdecl FUN_0054fd9a(gp4::Regs* r) {
    gp4::call_regs(0x0053ca14, *r);
}
GP4_IMPL(0x0054fd9a, FUN_0054fd9a, "regs() -> (cf, pf, af, zf, sf, of); gfields={0x0082fd34:u32{=0}}")
