#include <gp4/gp4.h>
#include <gp4/flags.h>

// Under pushal/popal: expands the text scripts 0x705 and 0x706 one after the other into the static buffer
// 0x00823100 (edi = 0x00823100; between them 0x0054dad5 writes the number [0x0081e5c4] with eax and bh = 0),
// terminates the text with a NUL at the advanced edi, then restores every register and runs 0x0053c135
// (esi = the menu item record) with them. Registers and flags are those 0x0053c135 leaves.
// FUNCTION: GP4 0x0053b9db
void __cdecl FUN_0053b9db(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.edi = 0x00823100u;
    c.esi = 0x705u;
    gp4::call_regs(0x0054d798, c);
    c.eax = GP4_GLOBAL(uint32_t, 0x0081e5c4);
    c.ebx = c.ebx & 0xffff00ffu;
    gp4::call_regs(0x0054dad5, c);
    c.esi = 0x706u;
    gp4::call_regs(0x0054d798, c);
    GP4_FIELD(uint8_t, c.edi, 0) = 0u;
    r->eflags = gp4::flags::merge(r->eflags, c.eflags);
    gp4::call_regs(0x0053c135, *r);
}
GP4_IMPL(0x0053b9db, FUN_0053b9db, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:ptr[0x20]:bytes, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=script_0054d798+script_all_00835846+list_00549db9+pool_00549db9+textout_0054d211")
