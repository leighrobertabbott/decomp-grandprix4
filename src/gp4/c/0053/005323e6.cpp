#include <gp4/gp4.h>
#include <gp4/flags.h>

// Resets the current animation frame number [0x0082fd70] to -1 (0x0053e626), then dispatches on the byte
// [0x007c2ea9]: 0x80 runs 0x00527a60, 0x44 runs 0x00527abf. al holds that byte on exit (upper eax stays 0xffffff);
// registers and flags come back as the callees (or the last compare) leave them.
// FUNCTION: GP4 0x005323e6
void __cdecl FUN_005323e6(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    c.eax = 0xffffffffu;
    gp4::call_regs(0x0053e626, c);
    const uint32_t kind = GP4_GLOBAL(uint8_t, 0x007c2ea9);
    c.eax = (c.eax & 0xffffff00u) | kind;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(kind, 0x80u));
    if (kind == 0x80u) {
        gp4::call_regs(0x00527a60, c);
    } else {
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(kind, 0x44u));
        if (kind == 0x44u) {
            gp4::call_regs(0x00527abf, c);
        }
    }
    *r = c;
}
GP4_IMPL(0x005323e6, FUN_005323e6, "regs(ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_all_00835846; gfields={0x007c2ea9:u8{0x80,0x44,0,0x80,0x44}}; emu=skip:win32 PeekMessageA")
