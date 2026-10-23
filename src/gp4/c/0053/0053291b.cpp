#include <gp4/gp4.h>
#include <gp4/flags.h>

// Opens the 0x0081d298 screen when the mode byte 0x007aafd3 is 0xff: 0x0052863f, then screen text 0x2db through
// 0x00527f80, the screen push 0x0054faff (al = 1, esi = 0x0081d298), 0x0052865a, the event byte 0x007aafe0 is cleared,
// the event latches 0x0054b0ea / 0x0054b0ab run and the screen stack is popped by 0x0054fb87. Any other mode returns
// at once. Registers and flags come back as the last callee leaves them.
// FUNCTION: GP4 0x0053291b
void __cdecl FUN_0053291b(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    c.st_xin_mask = 0;
    c.st_xout_mask = 0;
    if (GP4_GLOBAL(uint8_t, 0x007aafd3) == 0xffu) {
        gp4::call_regs(0x0052863f, c);
        c.eax = 0x000002dbu;
        gp4::call_regs(0x00527f80, c);
        c.esi = 0x0081d298u;
        c.eax = (c.eax & 0xffffff00u) | 1u;
        gp4::call_regs(0x0054faff, c);
        gp4::call_regs(0x0052865a, c);
        GP4_GLOBAL(uint8_t, 0x007aafe0) = 0u;
        gp4::call_regs(0x0054b0ea, c);
        gp4::call_regs(0x0054b0ab, c);
        gp4::call_regs(0x0054fb87, c);
    } else {
        c.eflags = gp4::flags::merge(c.eflags, gp4::flags::sub8(GP4_GLOBAL(uint8_t, 0x007aafd3), 0xffu));
    }
    *r = c;
}
GP4_IMPL(0x0053291b, FUN_0053291b, "regs(eax:u32, ebx:u32, ecx:u32, edx:u32, esi:u32, edi:u32, ebp:u32) -> (eax, ebx, ecx, edx, esi, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32+layout=state_0054b978+mode_007aafd3+anim_0052822a+slots_005388ed+cells_00527eae+slot8_005388ba+surfcopy_00549d55+frame_0082fd70+case_0054fd4d+list_00549db9+tbl_0054fbfb+pop_005328eb; gfields={0x007aafdf:u8{=0xff,0,1}}; wall=3600; emu=skip:win32 PeekMessageA")
