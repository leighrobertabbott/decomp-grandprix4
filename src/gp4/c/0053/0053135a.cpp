#include <gp4/gp4.h>
#include <gp4/flags.h>

// Device-record gate followed by a screen run: 0x00531381 (CF = 1 exits at once). Otherwise
// eax = 0x2de is passed to the bare `ret` 0x00527f80, esi = the record 0x008272f3 goes to the screen
// runner 0x0053c8c8, and when that returns eax == 0 the pushal/popal routine 0x005313ed runs.
// Registers and flags thread through the callees.
// FUNCTION: GP4 0x0053135a
void __cdecl FUN_0053135a(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x00531381, c);
    if ((c.eflags & gp4::CF) == 0u) {
        c.eax = 0x2deu;
        gp4::call_regs(0x00527f80, c);
        c.esi = 0x008272f3u;
        gp4::call_regs(0x0053c8c8, c);
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::logic32(c.eax));
        if (c.eax == 0u) {
            gp4::call_regs(0x005313ed, c);
        }
    }
    *r = c;
}
GP4_IMPL(0x0053135a, FUN_0053135a, "regs() -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=cb_00531648+bits_007ad844+sel_00531859+flag_007ab020+mask6_00531381+surfcopy_00549d55+script_all_00835846; gfields={0x007aafd3:u8{=0}, 0x007ab020:u8{=0}, 0x007ad848:u32{=0xffffffff}, 0x007ad87c:u32{=0}, 0x00827174:u32{=0}, 0x00827166*3/0x3c:u8{=0}, 0x008272f7:u32{=0xffffffff}, 0x008272ff:u32[0..7], 0x00827303:u32[0..7]}; emu=skip:win32 GetPrivateProfileStringA")
