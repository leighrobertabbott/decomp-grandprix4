#include <gp4/gp4.h>
#include <gp4/flags.h>

// `cmp byte [0x81d426], 0 ; jne ret ; mov byte [0x7ab184], 0 ; ret`: clears the byte at 0x007ab184 when
// the byte at 0x0081d426 is zero. The flags are those of the compare.
// FUNCTION: GP4 0x0052f922
void __cdecl FUN_0052f922(gp4::Regs* r) {
    const uint32_t b = GP4_GLOBAL(uint8_t, 0x0081d426);
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(b, 0u));
    if (b == 0u) {
        GP4_GLOBAL(uint8_t, 0x007ab184) = 0u;
    }
}
GP4_IMPL(0x0052f922, FUN_0052f922, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32")
