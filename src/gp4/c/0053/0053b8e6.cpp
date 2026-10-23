#include <gp4/gp4.h>
#include <gp4/flags.h>

// Formats a line into the buffer 0x00823100 under pushal/popal and draws it: after the 0x0052acb7 prelude,
// eax = the dword [0x0081d360] and edi = the buffer go to the line builder 0x0052b0ea; popal brings every
// register back (and leaves the flags the builder produced); then the line is drawn with 0x0053c135
// (esi = the menu item record) and its registers and flags come back.
// FUNCTION: GP4 0x0053b8e6
void __cdecl FUN_0053b8e6(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x0052acb7, c);
    c.eax = GP4_GLOBAL(uint32_t, 0x0081d360);
    c.edi = 0x00823100u;
    gp4::call_regs(0x0052b0ea, c);

    gp4::Regs d = *r;
    d.st_in = 0;
    d.st_out = 0;
    d.eflags = c.eflags;
    gp4::call_regs(0x0053c135, d);
    *r = d;
}
GP4_IMPL(0x0053b8e6, FUN_0053b8e6, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:ptr[0x20]:bytes, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_all_00835846+list_00549db9+pool_00549db9+textout_0054d211")
