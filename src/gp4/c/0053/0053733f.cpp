#include <gp4/gp4.h>
#include <gp4/flags.h>

// Closes the log file (gp3log.txt): when the open flag byte [0x00829779] is 0xff, CloseHandle
// ([0x00829794], thunk 0x005a48ee) is called with ebx, ecx and edx saved around it and the flag is
// cleared. eax is the CloseHandle result on that path; the flags are those of `cmp byte
// [0x829779], 0xff` when the log is not open, else the ones CloseHandle leaves.
// FUNCTION: GP4 0x0053733f
void __cdecl Log_Close(gp4::Regs* r) {
    const uint8_t opened = GP4_GLOBAL(uint8_t, 0x00829779);
    if (opened != 0xffu) {
        r->eflags = gp4::flags::merge(r->eflags, gp4::flags::sub8(opened, 0xffu));
        return;
    }
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(opened, 0xffu));
    const uint32_t args[1] = {GP4_GLOBAL(uint32_t, 0x00829794)};
    gp4::call_regs_stdcall(0x005a48ee, c, args);
    GP4_GLOBAL(uint8_t, 0x00829779) = 0u;
    r->eax = c.eax;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
}
GP4_IMPL(0x0053733f, Log_Close, "regs(eax:u32) -> (eax, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x00829779:u8{0xff,0,1}, 0x00829794:u32{=0x3000,0x3004,0x3008}}")
