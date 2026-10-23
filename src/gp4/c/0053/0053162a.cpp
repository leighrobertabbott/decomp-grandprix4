#include <gp4/gp4.h>
#include <gp4/flags.h>

// `pushal`; tests the device bitmap with 0x00531847 (CF = selected bit). When it is set runs
// 0x00531803, 0x00477d70, 0x005303f7 and 0x004781b0 with the registers flowing from call to call.
// `popal` restores the registers but not the flags, which stay those of the last flag writer.
// FUNCTION: GP4 0x0053162a
void __cdecl FUN_0053162a(gp4::Regs* r) {
    gp4::Regs c = *r;
    gp4::call_regs(0x00531847, c);
    if (c.eflags & gp4::CF) {
        gp4::call_regs(0x00531803, c);
        gp4::call_regs(0x00477d70, c);
        gp4::call_regs(0x005303f7, c);
        gp4::call_regs(0x004781b0, c);
    }
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0053162a, FUN_0053162a, "regs() -> (cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=cb_00531648+bits_007ad844+sel_00531859+rsrec_007ad638; gfields={0x00a662b8:u32{=0,1,1,1}}; emu=skip:win32 GetPrivateProfileStringA")
