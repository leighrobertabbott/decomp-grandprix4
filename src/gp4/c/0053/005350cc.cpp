#include <gp4/gp4.h>

// Runs the screen routine 0x0053f0d6 and then falls into the shared state-machine body at
// 0x00534ffe (`call 0x53f0d6; jmp 0x534ffe`); registers and flags thread through both.
// FUNCTION: GP4 0x005350cc
void __cdecl FUN_005350cc(gp4::Regs* r) {
    gp4::call_regs(0x0053f0d6, *r);
    gp4::call_regs(0x00534ffe, *r);
}
GP4_IMPL(0x005350cc, FUN_005350cc, "regs() -> (eax, ecx, edx, esi, cf, pf, af, zf, sf, of); globals=layout=idx_00535239+sel_0053aab9+case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70+menu_0084300a+mitems_0053ddbb+save_0053ddbb+mode_007aafd3; emu=skip:win32 PeekMessageA")
