#include <gp4/gp4.h>
#include <gp4/flags.h>

// Effects update: does nothing when the byte [0x00933990] is set (the flags are those of `test byte, 0xff`).
// Otherwise it latches the generator bytes (0x004015e8), stores [0x0066d814] + [0x00679b10] to [0x00866db8], steps the
// 0x140 effect records (0x004440be) and runs the effect spawner 0x005538e1. Registers and flags come back as the last
// callee leaves them.
// FUNCTION: GP4 0x00552cd0
void __cdecl FUN_00552cd0(gp4::Regs* r) {
    const uint32_t disabled = GP4_GLOBAL(uint8_t, 0x00933990);
    r->eflags = gp4::flags::merge(r->eflags, gp4::flags::logic8(disabled));
    if (disabled != 0u) {
        return;
    }
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    gp4::call_regs(0x004015e8, c);
    const uint32_t base = GP4_GLOBAL(uint32_t, 0x0066d814);
    const uint32_t extra = GP4_GLOBAL(uint32_t, 0x00679b10);
    const uint32_t total = base + extra;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::add32(base, extra));
    c.eax = total;
    GP4_GLOBAL(uint32_t, 0x00866db8) = total;
    gp4::call_regs(0x004440be, c);
    gp4::call_regs(0x005538e1, c);
    *r = c;
}
GP4_IMPL(0x00552cd0, FUN_00552cd0, "regs() -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=layout=clock_0066d814+recs_005539d1+recs_0063bd7c; gfields={0x00933990:u8{=0,0,1}, 0x00865c14:u32{=0}, 0x00679b10:u32[0..0x1000]}")
