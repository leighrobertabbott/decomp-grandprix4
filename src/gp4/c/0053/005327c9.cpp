#include <gp4/gp4.h>

// Runs 0x0054acd3 (which reports its outcome in CF: set when it did nothing). When CF is set: eax = 0x321,
// 0x00527f80 (a bare ret), 0x005327ec, the screen runner 0x0053c8af and 0x0054ad3c. Registers and flags thread
// through the callees.
// FUNCTION: GP4 0x005327c9
void __cdecl FUN_005327c9(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    gp4::call_regs(0x0054acd3, c);
    if ((c.eflags & 1u) != 0u) {
        c.eax = 0x321u;
        gp4::call_regs(0x00527f80, c);
        gp4::call_regs(0x005327ec, c);
        gp4::call_regs(0x0053c8af, c);
        gp4::call_regs(0x0054ad3c, c);
    }
    *r = c;
}
GP4_IMPL(0x005327c9, FUN_005327c9, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70+menu_0084300a+mitems_0053ddbb+save_0053ddbb+mode_007aafd3; emu=skip:win32 PeekMessageA")
