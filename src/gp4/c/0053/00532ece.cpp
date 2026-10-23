#include <gp4/gp4.h>

// `call 0x005327c9 ; ret`: tail wrapper. The callee asks 0x0054acd3 and, when it returns CF, runs
// 0x00527f80 / 0x005327ec / the wait 0x0053c8af / 0x0054ad3c; the wait reaches the message pump
// 0x00509b50 (via 0x0053d350 / 0x0054a2c3) and so PeekMessageA. Registers and flags come back as the
// callee leaves them.
// FUNCTION: GP4 0x00532ece
void __cdecl FUN_00532ece(gp4::Regs* r) {
    gp4::call_regs(0x005327c9, *r);
}
GP4_IMPL(0x00532ece, FUN_00532ece, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70+menu_0084300a+mitems_0053ddbb+save_0053ddbb+mode_007aafd3; emu=skip:win32 PeekMessageA")
