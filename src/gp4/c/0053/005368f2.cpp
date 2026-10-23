#include <gp4/gp4.h>

// Shows the message box record 0x008293e8 (0x0053c8c8) with the front-end transition flag [0x007aafe0]
// forced to 0xff: 0x0054b0ea runs before and after the box (once with the flag set, once with the
// saved value put back). edx and esi are pushed and restored; dl holds the saved flag byte meanwhile.
// Flags and the other registers are what the last 0x0054b0ea leaves.
// FUNCTION: GP4 0x005368f2
void __cdecl FUN_005368f2(gp4::Regs* r) {
    gp4::Regs c = *r;
    c.st_in = 0;
    c.st_out = 0;
    const uint32_t saved_flag = GP4_GLOBAL(uint8_t, 0x007aafe0);
    c.edx = (c.edx & 0xffffff00u) | saved_flag;
    const uint32_t pushed_edx = c.edx;
    GP4_GLOBAL(uint8_t, 0x007aafe0) = 0xffu;
    gp4::call_regs(0x0054b0ea, c);
    c.esi = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GP4_ARRAY(uint8_t, 0x008293e8)));
    gp4::call_regs(0x0053c8c8, c);
    c.edx = pushed_edx;
    GP4_GLOBAL(uint8_t, 0x007aafe0) = static_cast<uint8_t>(c.edx);
    gp4::call_regs(0x0054b0ea, c);
    c.esi = r->esi;
    c.edx = r->edx;
    *r = c;
}
GP4_IMPL(0x005368f2, FUN_005368f2, "regs(eax:u32, edx:u32) -> (eax, ebx, ecx, edi, ebp, cf, pf, af, zf, sf, of); globals=fuzz:i32; gfields={0x007aafd3:u8{=0,1,2}, 0x00a562e9:u8{=0}, 0x00835846*0x400/4:ptr[64]:layout=msgtxt_00536920, 0x008293ec:u32{=0xffffffff,0,1}, 0x008293f4:u32[0..0x3ff], 0x008293f8:u32[0..0x3ff]}")
