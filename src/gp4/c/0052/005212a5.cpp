#include <gp4/gp4.h>
#include <gp4/flags.h>

// Sound update (0x005188bc), then the byte [0x00852df2] decides: set -> [0x0095404c] = 0 and the
// gated update 0x00518479 runs; clear -> [0x0095404c] = 0x80. The callees keep every register, so
// only the flags change: those of `test byte [0x852df2], 0xff`, or the ones 0x00518479 leaves.
// FUNCTION: GP4 0x005212a5
void __cdecl FUN_005212a5(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x005188bc, c);

    const uint8_t flag = GP4_GLOBAL(uint8_t, 0x00852df2);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic8(flag));
    if (flag != 0u) {
        GP4_GLOBAL(uint8_t, 0x0095404c) = 0u;
        gp4::call_regs(0x00518479, c);
    } else {
        GP4_GLOBAL(uint8_t, 0x0095404c) = 0x80u;
    }
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x005212a5, FUN_005212a5, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x0088f6e1:u8{=0,1}, 0x007ad868:u8{=0,1}}")
