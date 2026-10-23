#include <gp4/gp4.h>

// `call 0x0052cbc9 ; ret`: tail wrapper. The callee dispatches on [0x7aafd3] / [0x7ab020] to the menu
// event loops 0x0052cbef / 0x0052ccae, which never return until the screen is left; both reach the
// message pump 0x00509b50 (via 0x0054aff0 / 0x0054a2c3) and so PeekMessageA. Registers and flags come
// back as the callee leaves them.
// FUNCTION: GP4 0x00532354
void __cdecl FUN_00532354(gp4::Regs* r) {
    gp4::call_regs(0x0052cbc9, *r);
}
GP4_IMPL(0x00532354, FUN_00532354, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=case_0054fd4d+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70+menu_0084300a+mitems_0053ddbb+save_0053ddbb+script_all_00835846+mode_007aafd3; gfields={0x007ab020:u8{0,1}}; emu=skip:win32 PeekMessageA")
