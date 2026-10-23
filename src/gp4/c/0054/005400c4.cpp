#include <gp4/gp4.h>
#include <gp4/flags.h>

// Confirmation prompt: when the two session ids compared by 0x00541a0a are equal, the dialog record 0x0083060c runs
// through the screen runner 0x0053c8c8. Answer 1 gives eax = 0; any other answer runs the dialog sequence 0x005400f3
// and gives eax = -1. Different ids give eax = 0. esi = the record on the dialog paths; the flags are those of the last
// compare (`cmp eax, 1`) or of the callee.
// FUNCTION: GP4 0x005400c4
void __cdecl FUN_005400c4(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    gp4::call_regs(0x00541a0a, c);
    if ((c.eflags & gp4::ZF) != 0u) {
        c.esi = 0x0083060cu;
        gp4::call_regs(0x0053c8c8, c);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub32(c.eax, 1u));
        if (c.eax == 1u) {
            c.eax = 0u;
        } else {
            gp4::call_regs(0x005400f3, c);
            c.eax = 0xffffffffu;
        }
    } else {
        c.eax = 0u;
    }
    *r = c;
}
GP4_IMPL(0x005400c4, FUN_005400c4, "regs(ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_all_00835846; gfields={0x00a562e9:u8{=0}, 0x00b1bb40:u32{=0,1}, 0x00ae6b64:u32{=0,1}}; emu=skip:win32 PeekMessageA")
