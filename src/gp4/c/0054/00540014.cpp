#include <gp4/gp4.h>
#include <gp4/flags.h>

// Runs the front-end wait 0x0053c8c8 on the screen record at 0x00830620 (esi). When it returns 1 the
// routine returns 0 (flags of `cmp eax, 1`); otherwise it runs the menu state change 0x00540035 and
// returns -1. The registers and flags the callees leave carry through.
// FUNCTION: GP4 0x00540014
void __cdecl FUN_00540014(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.esi = 0x00830620u;
    gp4::call_regs(0x0053c8c8, c);
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 1u));
    if (c.eax == 1u) {
        c.eax = 0u;
    } else {
        gp4::call_regs(0x00540035, c);
        c.eax = 0xffffffffu;
    }
    *r = c;
}
GP4_IMPL(0x00540014, FUN_00540014, "regs(ebx:u32, edx:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x00a562e9:u8{=0,1}, 0x00830624:i32{=-1,0,1}, 0x0083062c:u32[0..7], 0x00830630:u32[0..7], 0x00835846*8/4:ptr[0x40]:u8{=0x41,0x20,0x11,0}}; emu=skip:win32 PeekMessageA")
